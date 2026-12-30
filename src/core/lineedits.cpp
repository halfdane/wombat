#include "lineedits.h"

#include "todosyntax.h"

#include <algorithm>

namespace wombat
{

namespace
{

bool isEditable(const TodoLine &line)
{
    return !line.parsed().blank;
}

void appendToken(QByteArray &content, const QByteArray &token)
{
    if (!content.isEmpty()) {
        content += ' ';
    }
    content += token;
}

void removeSpan(QByteArray &content, qsizetype start, qsizetype length)
{
    if (start + length < content.size() && syntax::isSeparator(content[start + length])) {
        ++length;
    } else if (start > 0 && syntax::isSeparator(content[start - 1])) {
        --start;
        ++length;
    }
    content.remove(start, length);
}

bool isTagNamed(const QByteArray &content, const Token &token, const QByteArray &key)
{
    return token.kind == Token::Kind::Tag && sliceOf(content, token.key) == key;
}

bool isStoredPriority(const QByteArray &content, const Token &token)
{
    const QByteArray value = sliceOf(content, token.value);
    return isTagNamed(content, token, "pri") && value.size() == 1 && syntax::isPriorityLetter(value[0]);
}

QByteArray priorityPrefix(char priority)
{
    return QByteArray("(") + priority + ") ";
}

qsizetype completionPrefixLength(const TodoLine &line)
{
    const auto &completionDate = line.parsed().completionDate;
    if (!completionDate) {
        return 2;
    }
    return std::min(completionDate->end() + 1, qsizetype(line.content().size()));
}

}

EditResult setPriority(TodoLine &line, std::optional<char> priority)
{
    if (!isEditable(line) || line.isCompleted()) {
        return EditResult::NotApplicable;
    }
    if (priority && !syntax::isPriorityLetter(*priority)) {
        return EditResult::Rejected;
    }
    QByteArray content = line.content();
    if (line.parsed().priority) {
        content.remove(0, 4);
    }
    if (priority) {
        content.prepend(priorityPrefix(*priority));
    }
    line.setContent(std::move(content));
    return EditResult::Applied;
}

EditResult complete(TodoLine &line, const QDate &completionDate)
{
    if (!isEditable(line) || line.isCompleted()) {
        return EditResult::NotApplicable;
    }
    if (!completionDate.isValid()) {
        return EditResult::Rejected;
    }
    const auto stored = line.priority();
    QByteArray content = "x " + syntax::isoDate(completionDate) + ' ' + line.content().mid(stored ? 4 : 0);
    if (stored) {
        appendToken(content, QByteArray("pri:") + *stored);
    }
    line.setContent(std::move(content));
    return EditResult::Applied;
}

EditResult uncomplete(TodoLine &line)
{
    if (!isEditable(line) || !line.isCompleted()) {
        return EditResult::NotApplicable;
    }
    QByteArray content = line.content();
    std::optional<char> restored;
    const auto &tokens = line.parsed().tokens;
    const auto stored = std::find_if(tokens.begin(), tokens.end(), [&](const Token &token) {
        return isStoredPriority(line.content(), token);
    });
    if (stored != tokens.end()) {
        restored = sliceOf(line.content(), stored->value)[0];
        removeSpan(content, stored->span.start, stored->span.length);
    }
    content.remove(0, completionPrefixLength(line));
    if (restored) {
        content.prepend(priorityPrefix(*restored));
    }
    line.setContent(std::move(content));
    return EditResult::Applied;
}

EditResult setTag(TodoLine &line, const QString &key, const QString &value)
{
    if (!isEditable(line)) {
        return EditResult::NotApplicable;
    }
    const QByteArray keyBytes = key.toUtf8();
    const QByteArray valueBytes = value.toUtf8();
    if (!syntax::isValidTagKey(keyBytes) || !syntax::isValidTagValue(valueBytes)) {
        return EditResult::Rejected;
    }
    QByteArray content = line.content();
    const auto &tokens = line.parsed().tokens;
    const auto existing = std::find_if(tokens.begin(), tokens.end(), [&](const Token &token) {
        return isTagNamed(line.content(), token, keyBytes);
    });
    if (existing != tokens.end()) {
        content.replace(existing->value.start, existing->value.length, valueBytes);
    } else {
        appendToken(content, keyBytes + ':' + valueBytes);
    }
    line.setContent(std::move(content));
    return EditResult::Applied;
}

EditResult removeTag(TodoLine &line, const QString &key)
{
    const QByteArray keyBytes = key.toUtf8();
    QByteArray content = line.content();
    const auto &tokens = line.parsed().tokens;
    bool removed = false;
    for (auto it = tokens.crbegin(); it != tokens.crend(); ++it) {
        if (isTagNamed(line.content(), *it, keyBytes)) {
            removeSpan(content, it->span.start, it->span.length);
            removed = true;
        }
    }
    if (!removed) {
        return EditResult::NotApplicable;
    }
    line.setContent(std::move(content));
    return EditResult::Applied;
}

EditResult setDescription(TodoLine &line, const QString &description)
{
    if (!isEditable(line)) {
        return EditResult::NotApplicable;
    }
    if (description.contains(QLatin1Char('\n')) || description.contains(QLatin1Char('\r'))) {
        return EditResult::Rejected;
    }
    QByteArray content = line.content().left(line.parsed().descriptionStart);
    const QByteArray body = description.toUtf8();
    if (!content.isEmpty() && !syntax::isSeparator(content.back()) && !body.isEmpty()) {
        content += ' ';
    }
    content += body;
    line.setContent(std::move(content));
    return EditResult::Applied;
}

}
