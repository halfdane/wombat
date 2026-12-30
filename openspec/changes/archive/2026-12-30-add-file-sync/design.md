# Design

## Context

See proposal.md for motivation and specs/file-sync/spec.md for behavior.
`wombatcore` parses and edits bytes but does no I/O.
Per the missing-file rule in `openspec/project.md`, a moved or trashed file is simply missing, so no Dolphin or trash integration is needed.

## Goals / Non-Goals

**Goals:**
- One `TodoFile` object per path that always reflects disk and never overwrites an external change.
- No dirty buffer: the in-memory document is a cache of the disk.
- Deterministic tests with real files, real inotify and a real trash directory.

**Non-Goals:**
- Row-level diffs between document versions (done in `add-task-model`).
- Undo and redo.
- Following a moved file.
- Support for network file systems without inotify beyond best effort.

## Decisions

### A separate library `wombatsync`

`wombatcore` stays QtCore only and free of I/O.
`wombatsync` links `wombatcore`, QtCore and `KF6::CoreAddons`.
`TodoFile` is a `QObject` and lives in this library.

### KDirWatch for watching

`KDirWatch` handles files that do not exist yet, directories that vanish and reappear, and renames over the watched file.
`QFileSystemWatcher` loses its watch when the file is replaced and cannot watch missing paths.
Alternative: raw inotify.
Rejected because KDirWatch already wraps it, with fallbacks.

### Events only trigger reconciliation

Every KDirWatch signal (`created`, `deleted`, `dirty`) only starts a single-shot 100 ms timer if none is running.
The timer is not restarted, so latency is bounded by 100 ms even during endless writes.
`reconcile()` then looks at the disk and decides what happened, so the kind of event never matters.

### Reconcile algorithm

1. Resolve the path with `QFileInfo::canonicalFilePath`, and watch both the path and the resolved target.
2. If the path is not a regular file: state Missing (or Error if it exists but cannot be read) and keep the last content.
3. Otherwise read all bytes.
4. If the bytes equal the cached bytes and the state does not change, do nothing.
5. Otherwise parse, update the cache and emit `changed(Origin::External)`, or `reappeared()` when coming from Missing.

Own saves update the cache before the watcher fires, so step 4 suppresses them without any special flag.

### Edits are transactions on disk content

`TodoFile::transact(fn)` does the following up to three times:
1. Reconcile now, so an unseen external change is adopted and reported first.
2. Parse the disk bytes into a fresh `TodoDocument` and call `fn(document)`.
3. If `fn` reports no change or failure, return.
4. Write the new bytes with `QSaveFile`, but first re-read the file and compare it with the bytes `fn` started from.
5. If they differ, retry from step 1.

After three attempts the result is `Conflict`.
The remaining race between the last compare and the rename is microseconds long and is documented as a known limit.
`edit(anchor, op)` is a convenience over `transact` using line relocation.

Alternative: lock files or `flock`.
Rejected because other programs do not honor them.
Alternative: keep an edited buffer and merge.
Rejected because a merge can silently produce data nobody wrote.

### Line relocation lives in core

`LineAnchor { index, expectedContent }` and `locateLine(document, anchor)` are in `wombatcore`, because they are pure functions on documents.
Order of attempts: same index with equal content, else the single line with equal content, else not found.

### Symlinks

`QSaveFile` writes through a symlink and keeps the link.
The watcher watches both the path and its canonical target, and re-resolves in every reconcile so a retargeted link is followed.

### Permissions

`QSaveFile` copies the mode of an existing file onto the new file.
Owner and group are not preserved, and hard links to the file are broken by the rename.
This is accepted and documented.

### Read-only detection

A file is not writable when `QFileInfo::isWritable` is false for it or the directory is not writable for the temporary file.
`TodoFile` exposes `isWritable()` and rejects edits with `ReadOnly`.
There is no non-atomic fallback.

### Result types

`transact` and `recreate` return a result enum: `Saved`, `Unchanged`, `Missing`, `ReadOnly`, `Conflict`, `IoError`.
They never throw.

### Public API sketch

- `TodoFile(path, parent)`: `state()`, `document()`, `path()`, `isWritable()`, `lastError()`.
- Signals: `changed(Origin)`, `stateChanged(State)`, `reappeared()`.
- Methods: `transact(fn)`, `edit(anchor, op)`, `recreate()`.
- Enums: `State { Ready, Missing, Error }`, `Origin { External, Local }`.

### Testing

- QtTest with `QTemporaryDir`, `QSignalSpy` and a 3 s timeout.
- External programs are simulated with plain file operations: append, write-and-rename, `QFile::remove`, `QFile::rename`, `QDir::rename` of the parent.
- Trashing uses `QFile::moveToTrash` with `XDG_DATA_HOME` pointing into the temp directory, so a real trash operation runs without touching the user's trash.
- A stress test appends lines from a second thread while the main thread performs edits, and asserts that every line of the final file is intact, that every edit ends as saved or conflict, and that the cache equals the disk after settling.
  It cannot assert that no appended line is lost, because the documented race window makes that unavoidable without locking.
- Write failures are provoked with a read-only directory and an oversized or invalid target.

## Risks / Trade-offs

- [inotify limits or unsupported file systems] -> KDirWatch falls back to stat polling, which is slower but still correct.
- [Remaining race between final compare and rename] -> Documented, microseconds wide, and the content check makes a lost update require an external write inside that window.
- [A different file with the same name is adopted silently] -> `reappeared()` lets the UI show a notice, and no edits are possible while missing.
- [Cross-filesystem moves look like deletes] -> Accepted by design.
- [Home-manager style read-only symlinks] -> They show as read-only, never as errors.
- [Tests depend on real inotify timing] -> Spies wait up to 3 s, and the reconcile timer is 100 ms, so there is wide margin.
