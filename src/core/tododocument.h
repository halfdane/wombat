#pragma once

#include "todoline.h"

#include <optional>

namespace wombat
{

struct LineAnchor {
    qsizetype index = 0;
    QByteArray expectedContent;
};

class TodoDocument
{
public:
    static TodoDocument fromBytes(const QByteArray &bytes);

    QByteArray toBytes() const;

    qsizetype lineCount() const;
    qsizetype taskCount() const;
    const TodoLine &line(qsizetype index) const;
    TodoLine &line(qsizetype index);
    const QList<TodoLine> &lines() const;

private:
    bool m_hasByteOrderMark = false;
    QList<TodoLine> m_lines;
};

std::optional<qsizetype> locateLine(const TodoDocument &document, const LineAnchor &anchor);

}
