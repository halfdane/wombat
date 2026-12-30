#include "tododocument.h"

#include <algorithm>

namespace wombat
{

namespace
{
const QByteArray byteOrderMark("\xEF\xBB\xBF", 3);
}

TodoDocument TodoDocument::fromBytes(const QByteArray &bytes)
{
    TodoDocument document;
    qsizetype pos = 0;
    if (bytes.startsWith(byteOrderMark)) {
        document.m_hasByteOrderMark = true;
        pos = byteOrderMark.size();
    }
    while (pos < bytes.size()) {
        const qsizetype newline = bytes.indexOf('\n', pos);
        if (newline < 0) {
            document.m_lines.append(TodoLine(bytes.mid(pos), LineTerminator::None));
            break;
        }
        const bool crlf = newline > pos && bytes[newline - 1] == '\r';
        const qsizetype contentEnd = crlf ? newline - 1 : newline;
        document.m_lines.append(TodoLine(bytes.mid(pos, contentEnd - pos), crlf ? LineTerminator::CrLf : LineTerminator::Lf));
        pos = newline + 1;
    }
    return document;
}

QByteArray TodoDocument::toBytes() const
{
    QByteArray bytes;
    if (m_hasByteOrderMark) {
        bytes += byteOrderMark;
    }
    for (const TodoLine &line : m_lines) {
        bytes += line.raw();
    }
    return bytes;
}

qsizetype TodoDocument::lineCount() const
{
    return m_lines.size();
}

qsizetype TodoDocument::taskCount() const
{
    return std::count_if(m_lines.begin(), m_lines.end(), [](const TodoLine &line) {
        return !line.isBlank();
    });
}

const TodoLine &TodoDocument::line(qsizetype index) const
{
    return m_lines.at(index);
}

TodoLine &TodoDocument::line(qsizetype index)
{
    return m_lines[index];
}

const QList<TodoLine> &TodoDocument::lines() const
{
    return m_lines;
}

std::optional<qsizetype> locateLine(const TodoDocument &document, const LineAnchor &anchor)
{
    if (anchor.index >= 0 && anchor.index < document.lineCount() && document.line(anchor.index).content() == anchor.expectedContent) {
        return anchor.index;
    }
    std::optional<qsizetype> found;
    for (qsizetype i = 0; i < document.lineCount(); ++i) {
        if (document.line(i).content() != anchor.expectedContent) {
            continue;
        }
        if (found) {
            return std::nullopt;
        }
        found = i;
    }
    return found;
}

}
