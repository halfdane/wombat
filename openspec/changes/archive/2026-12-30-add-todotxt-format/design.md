# Design

## Context

See proposal.md for motivation and specs/todotxt-format/spec.md for behavior.
`wombatcore` does not exist yet.
It must depend on QtCore only so that the app, the widget and the tests can all link it.

## Goals / Non-Goals

**Goals:**
- A byte-exact, line-oriented document model.
- Edits implemented as small byte-range replacements on one line.
- An API that later changes (file sync, models, editing) can build on without changing the format layer.

**Non-Goals:**
- File I/O, watching, locking or atomic saves.
- Document-level insert, remove and move of lines.
- Sorting, filtering and recurrence handling.

## Decisions

### Raw bytes are the truth, parsed fields are a view

Each line stores its raw content as `QByteArray` plus its terminator (none, LF or CRLF).
Serialization concatenates the stored parts, so an unmodified document cannot differ from its input.
Parsed fields are derived from the raw bytes and are never written back.

Alternative: parse into fields and re-render.
Rejected because it cannot guarantee byte-exact output for odd spacing, unknown tags or invalid UTF-8.

### Parse on bytes, decode only for presentation

All structural characters (space, tab, `+`, `@`, `:`, `(`, `)`, digits, `x`) are ASCII.
UTF-8 never encodes ASCII bytes inside multi-byte sequences, so tokenizing on bytes is safe.
Only strings handed to the UI are decoded with `QString::fromUtf8`.
Invalid bytes therefore cannot break parsing or round-trip.

Alternative: decode the whole file to `QString`.
Rejected because invalid UTF-8 would be altered on write.

### Token spans, not copies

The parser records, per line, byte ranges for marker, priority, completion date, creation date, description start and each project, context and tag.
Edits are `replace(range, bytes)` on the raw line, followed by a re-parse of that line.
This keeps unrelated bytes, including odd spacing, untouched.

### Line terminators are per line

A document stores the terminator of every line.
The last line may have none.
New lines, once added by later changes, use the terminator of the preceding line, or LF in an empty document.
A byte order mark is kept as part of the first line's raw bytes and is ignored by the parser when matching the start of the line.

### Whitespace

Space and tab separate tokens.
Markers and priorities require ASCII space as defined in the spec.
Other Unicode whitespace is ordinary text.

### Date handling

Dates are validated with `QDate` and must round-trip to the same `YYYY-MM-DD` string.
Invalid dates are plain description text.
The completion date is supplied by the caller, so the core never reads the clock and tests stay deterministic.

### Edit results

An edit returns a result that says applied, not applicable or rejected, without throwing.
A not applicable or rejected edit leaves the document unchanged.

### Public API sketch

- `TodoDocument`: `fromBytes`, `toBytes`, `lineCount`, `line(i)`, `taskCount`.
- `TodoLine`: `raw`, `terminator`, `isBlank`, and `task` when it is not blank.
- `Task`: `completed`, `priority`, `completionDate`, `creationDate`, `description`, `projects`, `contexts`, `tags`, `dueDate`, `thresholdDate`.
- Edit functions in `TodoEdit`: `setPriority`, `complete`, `uncomplete`, `setTag`, `removeTag`, `setDescription`.

The sketch is a guide.
Names may change during implementation as long as the spec scenarios hold.

### Testing

- QtTest unit tests, one or more per scenario, marked `spec: todotxt-format/<Requirement name>`.
- A property test with a fixed seed: random byte sequences and random line-structured inputs must round-trip, and every edit must leave all other lines byte-identical.
- An optional libFuzzer target `fuzz_roundtrip`, built only with `-DWOMBAT_FUZZ=ON` under clang, exercising the same properties.

### Completion and the `pri:` tag

Completing moves the priority into `pri:X` appended at the end of the line, as todo.txt-cli does.
Uncompleting restores it from the first `pri:` tag whose value is a single letter A to Z and removes that tag.

## Risks / Trade-offs

- [A second date after `x` is ambiguous in the wild] -> Follow the todo.txt spec: first date is completion, second is creation, and a single date is the completion date.
- [Re-parsing a line after each edit costs time] -> Lines are short, so the cost is negligible, and later models can batch.
- [Parsed spans become stale after an edit] -> Spans are private and recomputed on every raw change, so callers never hold them.
- [The `pri:` convention is not universal] -> Chosen for todo.txt-cli compatibility, and reversible by `uncomplete`.
