# Tasks

## 1. Scaffold and line relocation

- [ ] 1.1 Add `src/sync/` with the `wombatsync` library (wombatcore, QtCore, KF6::CoreAddons) and `tests/sync/` with a temp-directory test fixture, and verify `task build` and one smoke test pass
- [ ] 1.2 Add `LineAnchor` and `locateLine` to `wombatcore`, and verify tests for "Line relocation and conflicts" pass at document level

## 2. Loading and state

- [ ] 2.1 Implement `TodoFile` loading with the Ready, Missing and Error states, and verify tests for "Initial load" pass
- [ ] 2.2 Implement the `isWritable` and read-only detection, and verify tests for "Read-only files" pass

## 3. Watching

- [ ] 3.1 Implement KDirWatch watching with the bounded 100 ms reconcile timer and external change reporting, and verify tests for "External changes are picked up" pass
- [ ] 3.2 Cover atomic replacement and burst coalescing, and verify tests for "Atomic replacement by other programs" and "Bursts are coalesced" pass
- [ ] 3.3 Implement missing and reappearing handling including moved, trashed and removed directories, and verify tests for "Missing file" and "Reappearing file is loaded" pass
- [ ] 3.4 Watch symlink path and canonical target and re-resolve on each reconcile, and verify the "Change through the target" scenario passes

## 4. Saving

- [ ] 4.1 Implement `transact` with atomic saving, latest-content reads, compare-before-rename and three retries, and verify tests for "Atomic saving", "Edits apply to the latest content" and "Own writes are not external changes" pass
- [ ] 4.2 Implement `edit` with line relocation and conflict results, and verify the "Line relocation and conflicts" file-level scenarios pass
- [ ] 4.3 Cover symlink and permission preservation, and verify tests for "Symlinks and permissions are preserved" pass
- [ ] 4.4 Implement `recreate`, and verify tests for "Explicit recreation" pass
- [ ] 4.5 Add the concurrent-writer stress test, and verify it passes ten times in a row without losing a line

## 5. Wrap-up

- [ ] 5.1 Update `openspec/project.md` with the `wombatsync` library, and verify the text matches the source tree
- [ ] 5.2 Run `task check`, and verify the traceability script reports every requirement of `file-sync` as covered

## Workflow follow-up

- Archive the change after review.
- Verify that `openspec/specs/file-sync/spec.md` exists after archiving and `task check` still passes.
