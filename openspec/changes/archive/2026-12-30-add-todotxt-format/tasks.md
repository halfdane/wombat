# Tasks

## 1. Library scaffold

- [x] 1.1 Add `src/core/` with the `wombatcore` library (QtCore only), wire it into the root `CMakeLists.txt`, and verify `task build` succeeds
- [x] 1.2 Add `tests/core/` with a QtTest helper and one smoke test, register it with CTest, and verify `task test` runs it

## 2. Document model and round-trip

- [x] 2.1 Implement `TodoDocument` and `TodoLine` with raw bytes and per-line terminators, and verify tests for "Exact round-trip" pass (mixed endings, no final newline, BOM, invalid UTF-8)
- [x] 2.2 Implement blank line detection, and verify tests for "Blank lines are not tasks" and "Every input is accepted" pass
- [x] 2.3 Add the seeded property test for random-byte and random-line round-trip, and verify it passes in `task test`

## 3. Task parsing

- [x] 3.1 Implement marker and priority parsing, and verify tests for "Completion marker" and "Priority" pass
- [x] 3.2 Implement creation and completion date parsing with calendar validation, and verify tests for "Creation and completion dates" pass
- [x] 3.3 Implement project, context and tag parsing, and verify tests for "Projects and contexts" and "Key-value tags" pass
- [x] 3.4 Implement `dueDate` and `thresholdDate`, and verify tests for "Well-known date tags" pass

## 4. Edit operations

- [x] 4.1 Implement byte-range replacement with re-parse and the applied, not applicable and rejected results, and verify tests for "Edits change only the edited line" pass
- [x] 4.2 Implement `setPriority`, and verify tests for "Set and clear priority" pass
- [x] 4.3 Implement `complete` and `uncomplete`, and verify tests for "Complete a task" and "Uncomplete a task" pass
- [x] 4.4 Implement `setTag` and `removeTag`, and verify tests for "Set and remove tags" pass
- [x] 4.5 Implement `setDescription`, and verify tests for "Replace the description" pass
- [x] 4.6 Extend the property test so that every edit on a random document leaves all other lines byte-identical, and verify it passes

## 5. Fuzzing and wrap-up

- [x] 5.1 Add the optional `fuzz_roundtrip` libFuzzer target behind `-DWOMBAT_FUZZ=ON`, and verify it builds and runs for 30 seconds without findings in the dev shell
- [x] 5.2 Run `task check` and verify that the traceability script reports every requirement of `todotxt-format` as covered
- [x] 5.3 Update `openspec/project.md` if the library layout differs from the plan, and verify the text matches the tree

## Workflow follow-up

- Archive the change after review.
- Verify that `openspec/specs/todotxt-format/spec.md` exists after archiving and `task check` still passes.
