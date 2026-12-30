# Agent instructions for Wombat

Wombat is a todo.txt app and Plasma widget for KDE.
Team-wide agent policy applies.
This file adds repository facts.

## Read first

- `openspec/project.md` for ground rules, stack, conventions and planned capabilities.
- `openspec/config.yaml` for artifact rules.
- `CONTRIBUTING.md` for the human workflow.

## Workflow

- This project is spec-driven with OpenSpec.
- Use the `openspec-*` skills in `.agents/skills/` to propose, apply, archive and sync changes.
- Do not implement behavior that no spec describes.
- Propose first, wait for the user's review, then implement.
- If a spec is wrong or incomplete, update it through a change before coding.

## Environment

- Linux only. Never add macOS or Windows support, code paths or documentation.
- Run tools inside `nix develop`, for example `nix develop --command task check`.
- Entry points are in `Taskfile.yml`.
- Do not commit, push or archive a change unless the user asks.

## Checks

- Run `task check` before reporting completion.
- Every `### Requirement:` needs a test with the marker `spec: <capability>/<Requirement name>` under `tests/`.
- Never disable, skip or loosen a failing test.

## Code rules

- C++20, Qt 6, KDE Frameworks 6, CMake with ECM.
- Business logic goes into `wombatcore`, which depends on QtCore only.
- QML and Kirigami code stays thin.
- Do not add comments to code you write.
- Functions stay at most 40 lines and 30 statements, source files under 250 lines (tests under 400).
  `task lint` enforces this, so split by responsibility instead of raising limits.
- Before writing code for a generic problem, consider an established library and compare ease of use, completeness, size and complexity.
  Record the comparison in the change proposal or design.
- Do not add or change dependencies unless the task requires it.

## Invariants

- The todo.txt file is the only source of truth, with no database and no hidden metadata.
- Lines the user did not edit stay byte-for-byte identical, including unknown tags, line endings and a missing final newline.
- Writes are atomic and check for external changes first.
- A missing file makes the view read-only and is watched until it reappears.
- Never recreate a missing file without an explicit user action.

## Writing style

- One sentence per line in markdown, specs and text files.
- Only the minus sign `-` as a dash. No en or em dashes.
