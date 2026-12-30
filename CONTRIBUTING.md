# Contributing to Wombat

## Setup

```sh
nix develop
```

With direnv, `direnv allow` loads the shell automatically.
Only Linux is supported.

## Commands

- `task configure` configures the CMake build.
- `task build` builds everything.
- `task test` runs all tests.
- `task spec:validate` validates the OpenSpec files and checks that every requirement has a test.
- `task lint` checks function size with clang-tidy and file length.
- `task fuzz` runs the libFuzzer round-trip target for 30 seconds.
- `task check` runs everything and must pass before a change is finished.

## Spec-driven workflow

Wombat uses [OpenSpec](https://github.com/Fission-AI/OpenSpec).
Behavior is defined in specs before it is implemented.

1. Propose a change: `openspec/changes/<name>/` with a proposal, design, spec deltas and tasks.
2. Get the proposal reviewed.
3. Implement the tasks.
4. Archive the change, which merges its deltas into `openspec/specs/`.

Read `openspec/project.md` for the ground rules and the list of capabilities.
Do not write code for behavior that no spec describes.
If the code and a spec disagree, change the spec first.

## Tests

- Every `### Requirement:` in a spec needs at least one test.
- Mark the test with a comment containing `spec: <capability>/<Requirement name>`.
- `scripts/check-traceability.py` fails if a requirement has no test or a marker has no requirement.
- Never disable or loosen a failing test to make it pass.

## Code style

- C++20, Qt 6, KDE Frameworks 6.
- Business logic goes into `wombatcore`, which depends on QtCore only.
- UI code stays thin and uses Kirigami.
- Write self-documenting code.
- Keep functions at most 40 lines and 30 statements, and source files under 250 lines (tests under 400).
- Split by responsibility instead of growing a class: parsing, reading and editing are separate units.
- Prefer an established library over home-grown code when it fits, and justify the choice in the change proposal using ease of use, completeness, size and complexity.
- Do not add comments unless a tool or convention requires them.
- Do not add dependencies without a reason in the change proposal.

## Documentation style

- One sentence per line.
- Use only the minus sign `-` as a dash.

## Commits and pull requests

- One OpenSpec change per pull request where possible.
- Describe what changed and which requirements it covers.
- Do not mix unrelated changes.

## Ground rules that must not break

- The todo.txt file is the only source of truth.
- No data loss, and unedited lines stay byte-for-byte identical.
- External file changes never corrupt state.
- A missing file is never recreated without an explicit user action.
