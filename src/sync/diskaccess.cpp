#include "diskaccess.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace wombat
{

namespace
{

bool isLocationWritable(const QFileInfo &info)
{
    const QFileInfo target(info.canonicalFilePath());
    return target.isWritable() && QFileInfo(target.absolutePath()).isWritable();
}

}

DiskSnapshot snapshotOf(const QString &path)
{
    DiskSnapshot snapshot;
    const QFileInfo info(path);
    if (!info.exists()) {
        snapshot.state = FileState::Missing;
        return snapshot;
    }
    QFile file(path);
    if (!info.isFile() || !file.open(QIODevice::ReadOnly)) {
        snapshot.state = FileState::Error;
        snapshot.error = info.isFile() ? file.errorString() : QStringLiteral("Not a regular file");
        return snapshot;
    }
    snapshot.bytes = file.readAll();
    snapshot.writable = isLocationWritable(info);
    return snapshot;
}

std::optional<QByteArray> readFileBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    return file.readAll();
}

bool writeFileAtomically(const QString &path, const QByteArray &bytes, QString &error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        error = file.errorString();
        file.cancelWriting();
        return false;
    }
    return true;
}

}
