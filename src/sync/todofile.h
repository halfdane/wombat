#pragma once

#include "diskaccess.h"
#include "lineedits.h"
#include "tododocument.h"

#include <QObject>
#include <QTimer>

#include <functional>

class KDirWatch;

namespace wombat
{

enum class ChangeOrigin {
    External,
    Local,
};

enum class SaveResult {
    Saved,
    Unchanged,
    Missing,
    ReadOnly,
    Conflict,
    IoError,
};

class TodoFile : public QObject
{
    Q_OBJECT

public:
    enum class Outcome {
        Write,
        NoChange,
        Conflict,
    };

    explicit TodoFile(QString path, QObject *parent = nullptr);

    QString path() const;
    FileState state() const;
    const TodoDocument &document() const;
    bool isWritable() const;
    QString lastError() const;

    SaveResult transact(const std::function<bool(TodoDocument &)> &change);
    SaveResult transact(const std::function<Outcome(TodoDocument &)> &change);
    SaveResult edit(const LineAnchor &anchor, const std::function<EditResult(TodoLine &)> &operation);
    SaveResult recreate();

Q_SIGNALS:
    void changed(wombat::ChangeOrigin origin);
    void stateChanged(wombat::FileState state);
    void reappeared();

private:
    enum class Notify {
        Silent,
        Emit,
    };

    void reconcile(Notify notify);
    void emitReconciled(FileState previous, bool contentChanged);
    std::optional<SaveResult> unavailableResult();
    std::optional<SaveResult> attemptTransaction(const std::function<Outcome(TodoDocument &)> &change);
    void updateWatches();
    void scheduleReconcile();

    QString m_path;
    FileState m_state = FileState::Missing;
    QByteArray m_bytes;
    TodoDocument m_document;
    bool m_writable = false;
    QString m_lastError;
    KDirWatch *m_watch = nullptr;
    QString m_watchedTarget;
    QTimer m_timer;
};

}
