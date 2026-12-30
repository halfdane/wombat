# Proposal

## Why

Every other capability of Wombat reads or writes todo.txt lines.
The file is the only source of truth, so the parser and writer must never lose or alter data the user did not touch.
No behavior can be built or specified on top of the file until the format layer is defined.

## What Changes

- Define how a todo.txt line is split into marker, priority, dates, description, projects, contexts and key:value tags.
- Define that any input is accepted and that unmodified input is written back byte for byte.
- Define minimal, line-local edit operations: complete, uncomplete, set or clear priority, set or remove a tag, replace the description.
- Define the compatibility choices with todo.txt-cli and SimpleTask conventions (`due:`, `t:`, `h:`, `rec:`, `pri:`).
- Add the `wombatcore` library (QtCore only) with the parser, the writer and the edit operations.
- Add unit, property and fuzz tests for these behaviors.

## Capabilities

### New Capabilities

- `todotxt-format`: parsing, exact round-trip serialization and minimal line edits for todo.txt content.

### Modified Capabilities

None.

## Impact

- New code: `src/core/` (library `wombatcore`) and `tests/core/`.
- Build: root `CMakeLists.txt` gains `src/` and Qt 6 `Core` linkage only.
- No new dependencies beyond Qt 6 Core and Qt 6 Test.
- Out of scope: file watching, saving, document-level insert, remove and move, filtering and sorting.
  These belong to later changes (`add-file-sync`, `add-task-model`, `add-task-editing`).
