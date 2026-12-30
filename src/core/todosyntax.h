#pragma once

#include <QByteArray>
#include <QDate>

#include <optional>

namespace wombat::syntax
{

bool isSeparator(char c);
bool isTagKeyChar(char c);
bool isPriorityLetter(char c);
bool isValidTagKey(const QByteArray &key);
bool isValidTagValue(const QByteArray &value);
std::optional<QDate> parseDate(const QByteArray &text);
QByteArray isoDate(const QDate &date);

}
