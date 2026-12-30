#include "todofile.h"

#include <KDirWatch>

#include <QFileInfo>

namespace wombat
{

namespace
{
constexpr int reconcileDelayMs = 100;
constexpr int maxAttempts = 3;
}

TodoFile::TodoFile(QString path, QObject *parent)
    : QObject(parent)
    , m_path(QFileInfo(path).absoluteFilePath())
    , m_watch(new KDirWatch(this))
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(reconcileDelayMs);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        reconcile(Notify::Emit);
    });
    connect(m_watch, &KDirWatch::dirty, this, [this] {
        scheduleReconcile();
    });
    connect(m_watch, &KDirWatch::created, this, [this] {
        scheduleReconcile();
    });
    connect(m_watch, &KDirWatch::deleted, this, [this] {
        scheduleReconcile();
    });
    m_watch->addFile(m_path);
    reconcile(Notify::Silent);
}

QString TodoFile::path() const
{
    return m_path;
}

FileState TodoFile::state() const
{
    return m_state;
}

const TodoDocument &TodoFile::document() const
{
    return m_document;
}

bool TodoFile::isWritable() const
{
    return m_writable;
}

QString TodoFile::lastError() const
{
    return m_lastError;
}

SaveResult TodoFile::transact(const std::function<bool(TodoDocument &)> &change)
{
    return transact(std::function<Outcome(TodoDocument &)>([&change](TodoDocument &document) {
        return change(document) ? Outcome::Write : Outcome::NoChange;
    }));
}

SaveResult TodoFile::transact(const std::function<Outcome(TodoDocument &)> &change)
{
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        if (const auto result = attemptTransaction(change)) {
            return *result;
        }
    }
    m_lastError = QStringLiteral("The file kept changing while saving");
    return SaveResult::Conflict;
}

std::optional<SaveResult> TodoFile::unavailableResult()
{
    switch (m_state) {
    case FileState::Missing:
        return SaveResult::Missing;
    case FileState::Error:
        return SaveResult::IoError;
    case FileState::Ready:
        break;
    }
    if (!m_writable) {
        m_lastError = QStringLiteral("The file is read-only");
        return SaveResult::ReadOnly;
    }
    return std::nullopt;
}

std::optional<SaveResult> TodoFile::attemptTransaction(const std::function<Outcome(TodoDocument &)> &change)
{
    reconcile(Notify::Emit);
    if (const auto unavailable = unavailableResult()) {
        return unavailable;
    }

    const QByteArray base = m_bytes;
    TodoDocument document = TodoDocument::fromBytes(base);
    const Outcome outcome = change(document);
    if (outcome == Outcome::Conflict) {
        return SaveResult::Conflict;
    }
    const QByteArray updated = document.toBytes();
    if (outcome == Outcome::NoChange || updated == base) {
        return SaveResult::Unchanged;
    }
    if (readFileBytes(m_path) != std::optional<QByteArray>(base)) {
        return std::nullopt;
    }
    if (!writeFileAtomically(m_path, updated, m_lastError)) {
        return SaveResult::IoError;
    }
    m_bytes = updated;
    m_document = std::move(document);
    Q_EMIT changed(ChangeOrigin::Local);
    return SaveResult::Saved;
}

SaveResult TodoFile::edit(const LineAnchor &anchor, const std::function<EditResult(TodoLine &)> &operation)
{
    return transact(std::function<Outcome(TodoDocument &)>([&](TodoDocument &document) {
        const auto index = locateLine(document, anchor);
        if (!index) {
            return Outcome::Conflict;
        }
        return operation(document.line(*index)) == EditResult::Applied ? Outcome::Write : Outcome::NoChange;
    }));
}

SaveResult TodoFile::recreate()
{
    reconcile(Notify::Emit);
    if (m_state != FileState::Missing) {
        return SaveResult::Unchanged;
    }
    if (!writeFileAtomically(m_path, m_bytes, m_lastError)) {
        return SaveResult::IoError;
    }
    updateWatches();
    m_state = FileState::Ready;
    m_writable = true;
    m_lastError.clear();
    Q_EMIT stateChanged(FileState::Ready);
    Q_EMIT changed(ChangeOrigin::Local);
    return SaveResult::Saved;
}

void TodoFile::reconcile(Notify notify)
{
    updateWatches();

    const DiskSnapshot snapshot = snapshotOf(m_path);
    const FileState previous = m_state;
    const bool contentChanged = snapshot.state == FileState::Ready && snapshot.bytes != m_bytes;
    m_state = snapshot.state;
    m_lastError = snapshot.error;
    m_writable = snapshot.writable;
    if (snapshot.state == FileState::Ready && (contentChanged || previous != FileState::Ready)) {
        m_bytes = snapshot.bytes;
        m_document = TodoDocument::fromBytes(snapshot.bytes);
    }
    if (notify == Notify::Emit) {
        emitReconciled(previous, contentChanged);
    }
}

void TodoFile::emitReconciled(FileState previous, bool contentChanged)
{
    if (m_state != previous) {
        Q_EMIT stateChanged(m_state);
    }
    if (m_state == FileState::Ready && previous == FileState::Missing) {
        Q_EMIT reappeared();
    } else if (contentChanged) {
        Q_EMIT changed(ChangeOrigin::External);
    }
}

void TodoFile::updateWatches()
{
    const QString target = QFileInfo(m_path).canonicalFilePath();
    if (target.isEmpty() || target == m_watchedTarget) {
        return;
    }
    if (!m_watchedTarget.isEmpty() && m_watchedTarget != m_path) {
        m_watch->removeFile(m_watchedTarget);
    }
    m_watchedTarget = target;
    if (target != m_path) {
        m_watch->addFile(target);
    }
}

void TodoFile::scheduleReconcile()
{
    if (!m_timer.isActive()) {
        m_timer.start();
    }
}

}
