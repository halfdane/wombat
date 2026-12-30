# Wombat

Wombat is a todo.txt application for KDE Plasma.
It consists of a Kirigami desktop app and a Plasma widget that share one C++ core.

## Ground rules

- The todo.txt file is the only source of truth. There is no database and no hidden metadata.
- No data loss. Lines the user did not edit stay byte-for-byte identical, including unknown `key:value` tags, line endings and a missing final newline.
- External changes (edit, delete, trash, mv, atomic replace) are reflected in the UI immediately and never crash or corrupt state.
- Compatible with todo.txt-cli and SimpleTask conventions.
- Linux only (x86_64 and aarch64). macOS and Windows are out of scope.

## Tech stack

- C++20, Qt 6, KDE Frameworks 6, CMake with ECM.
- UI: QML with Kirigami and Kirigami Addons. Widget: Plasma 6 QML applet using the shared QML module.
- Business logic lives in `wombatcore` (QtCore only, no GUI, no I/O), exposed to QML through the `org.kde.wombat` module.
- `wombatsync` (QtCore and KF6 CoreAddons) loads, watches and saves one todo.txt file through `TodoFile`.
- Packaging and dev environment: Nix flake. Entry points are in `Taskfile.yml`.

## Conventions

- Code is self-documenting. No comments unless explicitly required.
- Sentences in documentation and specs are one per line.
- Specs live in `openspec/specs/<capability>/spec.md`. Changes go through `openspec/changes/`.
- Every `### Requirement:` has at least one test containing the marker `spec: <capability>/<Requirement name>` in a comment under `tests/`.
- `task check` must pass before a change is archived.
- `task lint` enforces the size limits: functions at most 40 lines and 30 statements, source files under 250 lines, tests under 400.

## Capabilities (planned)

- `todotxt-format`: parsing, writing, exact round-trip.
- `file-sync`: watching, atomic writes, conflict handling, missing and reappearing files.
- `file-management`: several files, done.txt pairing, recent files.
- `task-ordering`: file order and manual reordering.
- `filter-sort`: lists, projects, contexts, sorting.
- `task-editing`: add, edit, complete, delete, undo and redo.
- `app-shell`: the Kirigami app.
- `plasma-widget`: the Plasma applet.
- `quality`: performance, accessibility, translations.

## Missing file behavior

- When the open file's path disappears (delete, trash, mv), the view becomes read-only and keeps the last known content.
- The path stays watched. When a file appears at that path again, it is loaded automatically, a notice is shown and the undo history is cleared.
- The app never recreates a missing file without an explicit user action.
