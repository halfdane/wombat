# Proposal

## Why

The todo.txt file is the only source of truth and other programs edit it at the same time as Wombat.
Editors replace files atomically, users delete, move or trash them, and sync tools rewrite them.
Wombat must show the current file content immediately and must never overwrite an external change.
This must be defined before models and UI are built on top of it.

## What Changes

- Define how one todo.txt file is loaded, watched and reloaded, including external edits, atomic replacement, deletion, moving, trashing and restoring.
- Define the states of a file: ready, missing, error.
- Define that a missing file keeps its last content read-only, keeps being watched, and is loaded again when a file appears at its path.
- Define atomic saving, symlink and permission handling.
- Define edits as read-modify-write transactions on the latest disk content, with line relocation and conflict reporting.
- Define explicit recreation of a missing file from its last known content.
- Add the `wombatsync` library (QtCore and KDE Frameworks CoreAddons) with `TodoFile`.
- Add line relocation to `wombatcore`.

## Capabilities

### New Capabilities

- `file-sync`: loading, watching, reloading, atomic saving and conflict-safe edits of one todo.txt file.

### Modified Capabilities

None.

## Impact

- New code: `src/sync/` (library `wombatsync`), `tests/sync/`, a small addition in `src/core/`.
- New dependency: KDE Frameworks 6 CoreAddons (`KDirWatch`), already in the dev shell.
- Updates `openspec/project.md` with the new library.
- Out of scope: several files and done.txt pairing (`add-file-management`), list models and row diffs (`add-task-model`), undo and redo (`add-task-editing`), any UI.
