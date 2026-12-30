#include "todoline.h"

#include <algorithm>

namespace wombat
{

namespace
{

bool isSeparator(char c)
{
    return c == ' ' || c == '\t';
}

bool isTagKeyChar(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
}

bool isValidTagKey(const QByteArray &key)
{
    return !key.isEmpty() && std::all_of(key.begin(), key.end(), isTagKeyChar);
}

bool isValidTagValue(const QByteArray &value)
{
    const auto hasWhitespace = std::any_of(value.begin(), value.end(), [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    });
    return !value.isEmpty() && !hasWhitespace && !value.startsWith("//");
}

std::optional<QDate> parseDate(const QByteArray &text)
{
    if (text.size() != 10) {
        return std::nullopt;
    }
    for (qsizetype i = 0; i < text.size(); ++i) {
        const bool dash = i == 4 || i == 7;
        const bool digit = text[i] >= '0' && text[i] <= '9';
        if (dash != (text[i] == '-') || (!dash && !digit)) {
            return std::nullopt;
        }
    }
    const QDate date = QDate::fromString(QString::fromLatin1(text), Qt::ISODate);
    if (!date.isValid()) {
        return std::nullopt;
    }
    return date;
}

QByteArray isoDate(const QDate &date)
{
    return date.toString(Qt::ISODate).toLatin1();
}

bool isPriorityLetter(char c)
{
    return c >= 'A' && c <= 'Z';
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
    if (start + length < content.size() && isSeparator(content[start + length])) {
        ++length;
    } else if (start > 0 && isSeparator(content[start - 1])) {
        --start;
        ++length;
    }
    content.remove(start, length);
}

}

TodoLine::TodoLine(QByteArray content, LineTerminator terminator)
    : m_content(std::move(content))
    , m_terminator(terminator)
{
    parse();
}

const QByteArray &TodoLine::content() const
{
    return m_content;
}

LineTerminator TodoLine::terminator() const
{
    return m_terminator;
}

QByteArray TodoLine::raw() const
{
    switch (m_terminator) {
    case LineTerminator::Lf:
        return m_content + '\n';
    case LineTerminator::CrLf:
        return m_content + "\r\n";
    case LineTerminator::None:
        break;
    }
    return m_content;
}

bool TodoLine::isBlank() const
{
    return m_parsed.blank;
}

bool TodoLine::isCompleted() const
{
    return m_parsed.completed;
}

std::optional<char> TodoLine::priority() const
{
    if (!m_parsed.priority) {
        return std::nullopt;
    }
    return m_content[m_parsed.priority->start + 1];
}

std::optional<QDate> TodoLine::completionDate() const
{
    return dateOf(m_parsed.completionDate);
}

std::optional<QDate> TodoLine::creationDate() const
{
    return dateOf(m_parsed.creationDate);
}

std::optional<QDate> TodoLine::dueDate() const
{
    return dateTag("due");
}

std::optional<QDate> TodoLine::thresholdDate() const
{
    return dateTag("t");
}

QString TodoLine::description() const
{
    return QString::fromUtf8(m_content.mid(m_parsed.descriptionStart));
}

QStringList TodoLine::projects() const
{
    return tokenTexts(Token::Kind::Project);
}

QStringList TodoLine::contexts() const
{
    return tokenTexts(Token::Kind::Context);
}

QList<Tag> TodoLine::tags() const
{
    QList<Tag> result;
    for (const Token &token : m_parsed.tokens) {
        if (token.kind == Token::Kind::Tag) {
            result.append({QString::fromUtf8(slice(token.key)), QString::fromUtf8(slice(token.value))});
        }
    }
    return result;
}

EditResult TodoLine::setPriority(std::optional<char> priority)
{
    if (m_parsed.blank || m_parsed.completed) {
        return EditResult::NotApplicable;
    }
    if (priority && !isPriorityLetter(*priority)) {
        return EditResult::Rejected;
    }
    QByteArray content = m_content;
    if (m_parsed.priority && priority) {
        content[1] = *priority;
    } else if (m_parsed.priority) {
        content.remove(0, 4);
    } else if (priority) {
        content.prepend(QByteArray("(") + *priority + ") ");
    }
    replaceContent(std::move(content));
    return EditResult::Applied;
}

EditResult TodoLine::complete(const QDate &completionDate)
{
    if (m_parsed.blank || m_parsed.completed) {
        return EditResult::NotApplicable;
    }
    if (!completionDate.isValid()) {
        return EditResult::Rejected;
    }
    QByteArray content = "x " + isoDate(completionDate) + ' ' + m_content.mid(m_parsed.priority ? 4 : 0);
    if (const auto stored = priority()) {
        appendToken(content, QByteArray("pri:") + *stored);
    }
    replaceContent(std::move(content));
    return EditResult::Applied;
}

EditResult TodoLine::uncomplete()
{
    if (m_parsed.blank || !m_parsed.completed) {
        return EditResult::NotApplicable;
    }
    QByteArray content = m_content;
    std::optional<char> restored;
    for (const Token &token : m_parsed.tokens) {
        const QByteArray value = slice(token.value);
        if (token.kind == Token::Kind::Tag && slice(token.key) == "pri" && value.size() == 1 && isPriorityLetter(value[0])) {
            restored = value[0];
            removeSpan(content, token.span.start, token.span.length);
            break;
        }
    }
    qsizetype prefixEnd = 2;
    if (m_parsed.completionDate) {
        prefixEnd = std::min(m_parsed.completionDate->end() + 1, qsizetype(m_content.size()));
    }
    content.remove(0, prefixEnd);
    if (restored) {
        content.prepend(QByteArray("(") + *restored + ") ");
    }
    replaceContent(std::move(content));
    return EditResult::Applied;
}

EditResult TodoLine::setTag(const QString &key, const QString &value)
{
    if (m_parsed.blank) {
        return EditResult::NotApplicable;
    }
    const QByteArray keyBytes = key.toUtf8();
    const QByteArray valueBytes = value.toUtf8();
    if (!isValidTagKey(keyBytes) || !isValidTagValue(valueBytes)) {
        return EditResult::Rejected;
    }
    QByteArray content = m_content;
    const auto existing = std::find_if(m_parsed.tokens.begin(), m_parsed.tokens.end(), [&](const Token &token) {
        return token.kind == Token::Kind::Tag && slice(token.key) == keyBytes;
    });
    if (existing != m_parsed.tokens.end()) {
        content.replace(existing->value.start, existing->value.length, valueBytes);
    } else {
        appendToken(content, keyBytes + ':' + valueBytes);
    }
    replaceContent(std::move(content));
    return EditResult::Applied;
}

EditResult TodoLine::removeTag(const QString &key)
{
    const QByteArray keyBytes = key.toUtf8();
    QByteArray content = m_content;
    bool removed = false;
    for (auto it = m_parsed.tokens.crbegin(); it != m_parsed.tokens.crend(); ++it) {
        if (it->kind == Token::Kind::Tag && slice(it->key) == keyBytes) {
            removeSpan(content, it->span.start, it->span.length);
            removed = true;
        }
    }
    if (!removed) {
        return EditResult::NotApplicable;
    }
    replaceContent(std::move(content));
    return EditResult::Applied;
}

EditResult TodoLine::setDescription(const QString &description)
{
    if (m_parsed.blank) {
        return EditResult::NotApplicable;
    }
    if (description.contains(QLatin1Char('\n')) || description.contains(QLatin1Char('\r'))) {
        return EditResult::Rejected;
    }
    QByteArray content = m_content.left(m_parsed.descriptionStart);
    const QByteArray body = description.toUtf8();
    if (!content.isEmpty() && !isSeparator(content.back()) && !body.isEmpty()) {
        content += ' ';
    }
    content += body;
    replaceContent(std::move(content));
    return EditResult::Applied;
}

void TodoLine::replaceContent(QByteArray content)
{
    m_content = std::move(content);
    parse();
}

QByteArray TodoLine::slice(const Span &span) const
{
    return m_content.mid(span.start, span.length);
}

std::optional<QDate> TodoLine::dateOf(const std::optional<Span> &span) const
{
    if (!span) {
        return std::nullopt;
    }
    return parseDate(slice(*span));
}

std::optional<QDate> TodoLine::dateTag(const QByteArray &key) const
{
    for (const Token &token : m_parsed.tokens) {
        if (token.kind == Token::Kind::Tag && slice(token.key) == key) {
            return parseDate(slice(token.value));
        }
    }
    return std::nullopt;
}

QStringList TodoLine::tokenTexts(Token::Kind kind) const
{
    QStringList result;
    for (const Token &token : m_parsed.tokens) {
        if (token.kind == kind) {
            result.append(QString::fromUtf8(m_content.mid(token.span.start + 1, token.span.length - 1)));
        }
    }
    return result;
}

void TodoLine::parse()
{
    Parsed parsed;
    const QByteArray &c = m_content;
    const qsizetype size = c.size();

    parsed.blank = std::all_of(c.begin(), c.end(), isSeparator);
    if (parsed.blank) {
        m_parsed = parsed;
        return;
    }

    qsizetype pos = 0;
    if (c.startsWith("x ")) {
        parsed.completed = true;
        pos = 2;
    } else if (size >= 4 && c[0] == '(' && isPriorityLetter(c[1]) && c[2] == ')' && c[3] == ' ') {
        parsed.priority = Span{0, 3};
        pos = 4;
    }

    const auto takeDate = [&]() -> std::optional<Span> {
        const bool fits = pos + 10 <= size && (pos + 10 == size || c[pos + 10] == ' ');
        if (!fits || !parseDate(c.mid(pos, 10))) {
            return std::nullopt;
        }
        const Span span{pos, 10};
        pos = std::min(span.end() + 1, size);
        return span;
    };

    const auto firstDate = takeDate();
    if (parsed.completed) {
        if (firstDate) {
            parsed.completionDate = firstDate;
            parsed.creationDate = takeDate();
        }
    } else {
        parsed.creationDate = firstDate;
    }
    parsed.descriptionStart = pos;

    qsizetype i = pos;
    while (i < size) {
        while (i < size && isSeparator(c[i])) {
            ++i;
        }
        if (i >= size) {
            break;
        }
        qsizetype end = i;
        while (end < size && !isSeparator(c[end])) {
            ++end;
        }
        const Span span{i, end - i};
        if (span.length > 1 && c[i] == '+') {
            parsed.tokens.append({Token::Kind::Project, span, {}, {}});
        } else if (span.length > 1 && c[i] == '@') {
            parsed.tokens.append({Token::Kind::Context, span, {}, {}});
        } else {
            const qsizetype colon = c.indexOf(':', i);
            if (colon > i && colon + 1 < end) {
                const Span key{i, colon - i};
                const Span value{colon + 1, end - colon - 1};
                if (isValidTagKey(slice(key)) && isValidTagValue(slice(value))) {
                    parsed.tokens.append({Token::Kind::Tag, span, key, value});
                }
            }
        }
        i = end;
    }
    m_parsed = parsed;
}

}
