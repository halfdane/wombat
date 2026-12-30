#pragma once

#include "todoline.h"

namespace wombat
{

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

}
