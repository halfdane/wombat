#pragma once

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

namespace wombat
{

enum class LineTerminator {
    None,
    Lf,
    CrLf,
};

enum class EditResult {
    Applied,
    NotApplicable,
    Rejected,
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

    EditResult setPriority(std::optional<char> priority);
    EditResult complete(const QDate &completionDate);
    EditResult uncomplete();
    EditResult setTag(const QString &key, const QString &value);
    EditResult removeTag(const QString &key);
    EditResult setDescription(const QString &description);

private:
    struct Span {
        qsizetype start = 0;
        qsizetype length = 0;

        qsizetype end() const
        {
            return start + length;
        }
    };

    struct Token {
        enum class Kind {
            Project,
            Context,
            Tag,
        };

        Kind kind;
        Span span;
        Span key;
        Span value;
    };

    struct Parsed {
        bool blank = false;
        bool completed = false;
        std::optional<Span> priority;
        std::optional<Span> completionDate;
        std::optional<Span> creationDate;
        qsizetype descriptionStart = 0;
        QList<Token> tokens;
    };

    void parse();
    QByteArray slice(const Span &span) const;
    std::optional<QDate> dateOf(const std::optional<Span> &span) const;
    std::optional<QDate> dateTag(const QByteArray &key) const;
    QStringList tokenTexts(Token::Kind kind) const;
    void replaceContent(QByteArray content);

    QByteArray m_content;
    LineTerminator m_terminator;
    Parsed m_parsed;
};

}
