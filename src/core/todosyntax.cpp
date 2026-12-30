#include "todosyntax.h"

#include <algorithm>

namespace wombat::syntax
{

bool isSeparator(char c)
{
    return c == ' ' || c == '\t';
}

bool isTagKeyChar(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
}

bool isPriorityLetter(char c)
{
    return c >= 'A' && c <= 'Z';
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

}
