#pragma once

#include <QByteArray>
#include <QList>

#include <optional>

namespace wombat
{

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

struct ParsedLine {
    bool blank = false;
    bool completed = false;
    std::optional<Span> priority;
    std::optional<Span> completionDate;
    std::optional<Span> creationDate;
    qsizetype descriptionStart = 0;
    QList<Token> tokens;
};

ParsedLine parseLine(const QByteArray &content);

QByteArray sliceOf(const QByteArray &content, const Span &span);

}
