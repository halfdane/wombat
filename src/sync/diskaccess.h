#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace wombat
{

enum class FileState {
    Ready,
    Missing,
    Error,
};

struct DiskSnapshot {
    FileState state = FileState::Ready;
    QByteArray bytes;
    QString error;
    bool writable = false;
};

DiskSnapshot snapshotOf(const QString &path);
std::optional<QByteArray> readFileBytes(const QString &path);
bool writeFileAtomically(const QString &path, const QByteArray &bytes, QString &error);

}
