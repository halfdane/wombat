#include "todoline.h"

#include "todosyntax.h"

namespace wombat
{

TodoLine::TodoLine(QByteArray content, LineTerminator terminator)
    : m_content(std::move(content))
    , m_terminator(terminator)
    , m_parsed(parseLine(m_content))
{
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

const ParsedLine &TodoLine::parsed() const
{
    return m_parsed;
}

void TodoLine::setContent(QByteArray content)
{
    m_content = std::move(content);
    m_parsed = parseLine(m_content);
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
            result.append({QString::fromUtf8(sliceOf(m_content, token.key)), QString::fromUtf8(sliceOf(m_content, token.value))});
        }
    }
    return result;
}

std::optional<QDate> TodoLine::dateOf(const std::optional<Span> &span) const
{
    if (!span) {
        return std::nullopt;
    }
    return syntax::parseDate(sliceOf(m_content, *span));
}

std::optional<QDate> TodoLine::dateTag(const QByteArray &key) const
{
    for (const Token &token : m_parsed.tokens) {
        if (token.kind == Token::Kind::Tag && sliceOf(m_content, token.key) == key) {
            return syntax::parseDate(sliceOf(m_content, token.value));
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

}
