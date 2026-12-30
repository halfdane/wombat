# todotxt-format Specification

## Purpose

Defines how todo.txt content is parsed into tasks and written back.
Guarantees that no data is lost and that edits touch only the lines the user changed.

## Requirements

### Requirement: Every input is accepted
The system SHALL accept any byte sequence as todo.txt content and SHALL NOT reject, repair or drop any line.

#### Scenario: Garbage line
- **WHEN** a line contains text that matches no todo.txt syntax
- **THEN** it is a task whose description is the whole line

#### Scenario: Invalid UTF-8
- **WHEN** a line contains bytes that are not valid UTF-8
- **THEN** the line is still parsed and its bytes are kept

### Requirement: Blank lines are not tasks
The system SHALL treat lines that are empty or contain only spaces and tabs as blank lines that are kept but are not tasks.

#### Scenario: Blank line between tasks
- **WHEN** the content has a blank line between two tasks
- **THEN** it contains two tasks and the blank line stays at its position

### Requirement: Completion marker
The system SHALL treat a line as completed when it starts with a lowercase `x` followed by exactly one space.

#### Scenario: Completed task
- **WHEN** the line is `x 2024-05-02 2024-05-01 Write report`
- **THEN** the task is completed

#### Scenario: Marker without space
- **WHEN** the line is `xylophone lesson` or `X done`
- **THEN** the task is not completed

### Requirement: Priority
The system SHALL read a priority from `(A)` to `(Z)` followed by a space at the very start of an incomplete task.

#### Scenario: Priority at start
- **WHEN** the line is `(B) Call mom`
- **THEN** the priority is B and the description is `Call mom`

#### Scenario: Priority elsewhere
- **WHEN** the line is `Call mom (B)` or `x (B) Call mom`
- **THEN** the task has no priority

### Requirement: Creation and completion dates
The system SHALL read dates in `YYYY-MM-DD` form directly after the marker and priority.
For a completed task the first date is the completion date and a second date is the creation date.
For an incomplete task a single date is the creation date.

#### Scenario: Incomplete with creation date
- **WHEN** the line is `(A) 2024-05-01 Write report`
- **THEN** the creation date is 2024-05-01 and the description is `Write report`

#### Scenario: Completed with one date
- **WHEN** the line is `x 2024-05-02 Write report`
- **THEN** the completion date is 2024-05-02 and there is no creation date

#### Scenario: Impossible date
- **WHEN** the line is `2024-02-31 Write report`
- **THEN** the task has no creation date and the description is `2024-02-31 Write report`

### Requirement: Projects and contexts
The system SHALL read `+name` as a project and `@name` as a context when the token is preceded by the line start, a space or a tab and has at least one non-whitespace character after the sign.

#### Scenario: Several projects and contexts
- **WHEN** the line is `Fix door +home +garage @tools`
- **THEN** the projects are `home` and `garage` and the context is `tools`

#### Scenario: Sign inside a word
- **WHEN** the line is `mail a+b@example.com and + 5`
- **THEN** the task has no projects and no contexts

### Requirement: Key-value tags
The system SHALL read a token `key:value` as a tag when the key is non-empty and made of ASCII letters, digits, `_` or `-`, the value is non-empty, and the value does not start with `//`.
Tags keep their order and duplicates.

#### Scenario: Tag
- **WHEN** the line is `Pay rent due:2024-06-01 rec:1m`
- **THEN** the tags are `due=2024-06-01` and `rec=1m` in that order

#### Scenario: URL is not a tag
- **WHEN** the line is `Read https://example.com/a`
- **THEN** the task has no tags

#### Scenario: Unknown tag
- **WHEN** the line contains `foo:bar`
- **THEN** it is exposed as a tag and kept unchanged by every operation

### Requirement: Well-known date tags
The system SHALL expose the tags `due` and `t` as dates when their value is a valid `YYYY-MM-DD` date.

#### Scenario: Valid due date
- **WHEN** the line is `Pay rent due:2024-06-01`
- **THEN** the due date is 2024-06-01

#### Scenario: Invalid due date
- **WHEN** the line is `Pay rent due:soon`
- **THEN** the task has no due date and the tag `due=soon` is still present

### Requirement: Exact round-trip
The system SHALL write unmodified content back byte for byte.
This includes line endings per line, a missing final newline, a byte order mark, blank lines, trailing spaces and invalid UTF-8.

#### Scenario: Mixed line endings
- **WHEN** content with both LF and CRLF lines is parsed and written without changes
- **THEN** the output is identical to the input

#### Scenario: No final newline
- **WHEN** the content does not end with a line ending
- **THEN** the output does not end with a line ending either

#### Scenario: Random content
- **WHEN** arbitrary bytes are parsed and written without changes
- **THEN** the output is identical to the input

### Requirement: Edits change only the edited line
The system SHALL limit every edit to the bytes of one line and SHALL keep the line ending, all other lines and all unrelated bytes of that line unchanged.

#### Scenario: Edit in the middle
- **WHEN** the priority of the second of three tasks is set
- **THEN** the first and third lines are byte-identical and the second line changes only by the priority

#### Scenario: Odd spacing kept
- **WHEN** a tag is added to the line `Buy   milk  @shop`
- **THEN** the original spacing inside the line is kept

### Requirement: Set and clear priority
The system SHALL set, change or clear the priority of an incomplete task by editing only the priority token.

#### Scenario: Set priority
- **WHEN** priority C is set on `2024-05-01 Write report`
- **THEN** the line becomes `(C) 2024-05-01 Write report`

#### Scenario: Clear priority
- **WHEN** the priority is cleared on `(C) Write report`
- **THEN** the line becomes `Write report`

#### Scenario: Completed task
- **WHEN** a priority is set on a completed task
- **THEN** the line is unchanged and the edit reports that it was not applicable

### Requirement: Complete a task
The system SHALL complete an incomplete task by prefixing `x `, inserting the given completion date before an existing creation date, and moving a priority to a `pri:` tag.

#### Scenario: Complete with creation date
- **WHEN** `(A) 2024-05-01 Write report` is completed on 2024-05-02
- **THEN** the line becomes `x 2024-05-02 2024-05-01 Write report pri:A`

#### Scenario: Complete without creation date
- **WHEN** `Write report` is completed on 2024-05-02
- **THEN** the line becomes `x 2024-05-02 Write report`

#### Scenario: Already completed
- **WHEN** a completed task is completed again
- **THEN** the line is unchanged

### Requirement: Uncomplete a task
The system SHALL reopen a completed task by removing `x ` and the completion date and restoring a priority from a `pri:` tag.

#### Scenario: Reopen with stored priority
- **WHEN** `x 2024-05-02 2024-05-01 Write report pri:A` is reopened
- **THEN** the line becomes `(A) 2024-05-01 Write report`

#### Scenario: Reopen with one date
- **WHEN** `x 2024-05-02 Write report` is reopened
- **THEN** the line becomes `Write report`

### Requirement: Set and remove tags
The system SHALL set a tag by replacing the value of the first tag with that key, or by appending ` key:value` at the end of the line when none exists, and SHALL remove all tags with a given key on request.

#### Scenario: Replace value
- **WHEN** `due` is set to 2024-07-01 on `Pay rent due:2024-06-01`
- **THEN** the line becomes `Pay rent due:2024-07-01`

#### Scenario: Append tag
- **WHEN** `due` is set to 2024-07-01 on `Pay rent`
- **THEN** the line becomes `Pay rent due:2024-07-01`

#### Scenario: Remove tag
- **WHEN** `due` is removed from `Pay rent due:2024-06-01 +home`
- **THEN** the line becomes `Pay rent +home`

### Requirement: Replace the description
The system SHALL replace the text after marker, priority and dates with new text and SHALL keep marker, priority, dates and line ending.

#### Scenario: Replace text
- **WHEN** the text of `(A) 2024-05-01 Write report +work` is replaced with `Send report`
- **THEN** the line becomes `(A) 2024-05-01 Send report`

#### Scenario: Newline in new text
- **WHEN** the new text contains a line break
- **THEN** the edit is rejected and the line is unchanged
