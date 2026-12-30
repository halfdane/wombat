#pragma once

#include "lineparser.h"

#include <QDate>
#include <QString>
#include <QStringList>

namespace wombat
{

enum class LineTerminator {
    None,
    Lf,
    CrLf,
};

struct Tag {
    QString key;
    QString value;

    bool operator==(const Tag &other) const = default;
};

class TodoLine
{
public:
    TodoLine(QByteArray content, LineTerminator terminator);

    const QByteArray &content() const;
    LineTerminator terminator() const;
    QByteArray raw() const;
    const ParsedLine &parsed() const;
    void setContent(QByteArray content);

    bool isBlank() const;
    bool isCompleted() const;
    std::optional<char> priority() const;
    std::optional<QDate> completionDate() const;
    std::optional<QDate> creationDate() const;
    std::optional<QDate> dueDate() const;
    std::optional<QDate> thresholdDate() const;
    QString description() const;
    QStringList projects() const;
    QStringList contexts() const;
    QList<Tag> tags() const;

private:
    std::optional<QDate> dateOf(const std::optional<Span> &span) const;
    std::optional<QDate> dateTag(const QByteArray &key) const;
    QStringList tokenTexts(Token::Kind kind) const;

    QByteArray m_content;
    LineTerminator m_terminator;
    ParsedLine m_parsed;
};

}
