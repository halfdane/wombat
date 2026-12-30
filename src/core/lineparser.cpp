#include "lineparser.h"

#include "todosyntax.h"

#include <algorithm>

namespace wombat
{

namespace
{

bool hasPriorityPrefix(const QByteArray &c)
{
    return c.size() >= 4 && c[0] == '(' && syntax::isPriorityLetter(c[1]) && c[2] == ')' && c[3] == ' ';
}

std::optional<Span> takeDate(const QByteArray &c, qsizetype &pos)
{
    const qsizetype size = c.size();
    const bool fits = pos + 10 <= size && (pos + 10 == size || c[pos + 10] == ' ');
    if (!fits || !syntax::parseDate(c.mid(pos, 10))) {
        return std::nullopt;
    }
    const Span span{pos, 10};
    pos = std::min(span.end() + 1, size);
    return span;
}

qsizetype parseHead(const QByteArray &c, ParsedLine &parsed)
{
    qsizetype pos = 0;
    if (c.startsWith("x ")) {
        parsed.completed = true;
        pos = 2;
    } else if (hasPriorityPrefix(c)) {
        parsed.priority = Span{0, 3};
        pos = 4;
    }

    const auto firstDate = takeDate(c, pos);
    if (!parsed.completed) {
        parsed.creationDate = firstDate;
    } else if (firstDate) {
        parsed.completionDate = firstDate;
        parsed.creationDate = takeDate(c, pos);
    }
    return pos;
}

std::optional<Token> classifyTag(const QByteArray &c, const Span &span)
{
    const qsizetype colon = c.indexOf(':', span.start);
    if (colon <= span.start || colon + 1 >= span.end()) {
        return std::nullopt;
    }
    const Span key{span.start, colon - span.start};
    const Span value{colon + 1, span.end() - colon - 1};
    if (!syntax::isValidTagKey(sliceOf(c, key)) || !syntax::isValidTagValue(sliceOf(c, value))) {
        return std::nullopt;
    }
    return Token{Token::Kind::Tag, span, key, value};
}

std::optional<Token> classifyToken(const QByteArray &c, const Span &span)
{
    if (span.length > 1 && c[span.start] == '+') {
        return Token{Token::Kind::Project, span, {}, {}};
    }
    if (span.length > 1 && c[span.start] == '@') {
        return Token{Token::Kind::Context, span, {}, {}};
    }
    return classifyTag(c, span);
}

QList<Token> parseTokens(const QByteArray &c, qsizetype from)
{
    QList<Token> tokens;
    const qsizetype size = c.size();
    qsizetype i = from;
    while (i < size) {
        while (i < size && syntax::isSeparator(c[i])) {
            ++i;
        }
        qsizetype end = i;
        while (end < size && !syntax::isSeparator(c[end])) {
            ++end;
        }
        if (end > i) {
            if (const auto token = classifyToken(c, Span{i, end - i})) {
                tokens.append(*token);
            }
        }
        i = end;
    }
    return tokens;
}

}

ParsedLine parseLine(const QByteArray &content)
{
    ParsedLine parsed;
    parsed.blank = std::all_of(content.begin(), content.end(), syntax::isSeparator);
    if (parsed.blank) {
        return parsed;
    }
    parsed.descriptionStart = parseHead(content, parsed);
    parsed.tokens = parseTokens(content, parsed.descriptionStart);
    return parsed;
}

QByteArray sliceOf(const QByteArray &content, const Span &span)
{
    return content.mid(span.start, span.length);
}

}
