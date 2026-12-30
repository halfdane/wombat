# file-sync Specification

## Purpose

Keeps an in-memory view of one todo.txt file in sync with the disk in both directions.
Guarantees that external changes show up quickly and that no save overwrites a change made by another program.

## Requirements

### Requirement: Initial load
The system SHALL load the file at the given path when it is opened and report its content, or report the file as missing or unreadable.

#### Scenario: Existing file
- **WHEN** a file with three tasks is opened
- **THEN** the state is ready and the content has three tasks

#### Scenario: Path does not exist
- **WHEN** a path with no file is opened
- **THEN** the state is missing, the content is empty and the path is watched

#### Scenario: Path is not a readable file
- **WHEN** the path is a directory or the file cannot be read
- **THEN** the state is error and the reason is reported

### Requirement: External changes are picked up
The system SHALL reload the file and report the new content within one second after another program modified it.

#### Scenario: Append by another program
- **WHEN** another program appends a line to the open file
- **THEN** a change is reported and the new content contains the line

#### Scenario: Touch without change
- **WHEN** the file is rewritten with identical bytes
- **THEN** no change is reported

### Requirement: Atomic replacement by other programs
The system SHALL keep following the file when another program replaces it by writing a new file and renaming it over the old one.

#### Scenario: Editor-style save
- **WHEN** another program writes a temporary file next to the open file and renames it over the open file
- **THEN** the new content is reported and later modifications are still picked up

### Requirement: Bursts are coalesced
The system SHALL report one change for a burst of file system events and SHALL report the final content of the burst.

#### Scenario: Many quick writes
- **WHEN** another program writes the file twenty times within 50 milliseconds
- **THEN** at most a few changes are reported and the last reported content equals the final file content

### Requirement: Own writes are not external changes
The system SHALL NOT report its own saves as external changes.

#### Scenario: Save by the system
- **WHEN** the system saves an edit
- **THEN** the edit is reported once as a local change and no external change follows

### Requirement: Missing file
The system SHALL treat a file as missing when nothing exists at its path any more, whether it was deleted, moved, renamed, trashed or its directory disappeared.
It SHALL keep the last known content, reject all edits and keep watching the path.

#### Scenario: Deleted
- **WHEN** the open file is deleted
- **THEN** the state becomes missing and the last content stays available

#### Scenario: Moved
- **WHEN** the open file is moved to another name or directory
- **THEN** the state becomes missing and the system does not follow the file

#### Scenario: Trashed
- **WHEN** the open file is moved to the trash
- **THEN** the state becomes missing

#### Scenario: Directory removed
- **WHEN** the directory containing the open file is deleted
- **THEN** the state becomes missing

#### Scenario: Edit while missing
- **WHEN** an edit is requested while the file is missing
- **THEN** the edit is rejected and no file is created

### Requirement: Reappearing file is loaded
The system SHALL load a file that appears at the path of a missing file and report that it reappeared.

#### Scenario: Restored from trash
- **WHEN** the file is restored to its old path
- **THEN** the state becomes ready and the restored content is reported as a reappearance

#### Scenario: Directory recreated
- **WHEN** the directory and the file are recreated at the same path
- **THEN** the state becomes ready with the new content

#### Scenario: Different file with the same name
- **WHEN** a different file is created at the path
- **THEN** it is loaded like any reappearing file

### Requirement: Explicit recreation
The system SHALL recreate a missing file from its last known content only when explicitly requested.

#### Scenario: Recreate
- **WHEN** recreation is requested for a missing file whose directory exists
- **THEN** the file is written with the last known content and the state becomes ready

#### Scenario: Directory missing
- **WHEN** recreation is requested and the directory does not exist
- **THEN** the request fails with an error and nothing is created

### Requirement: Atomic saving
The system SHALL save by writing a complete new file next to the target and renaming it over the target, so a failure leaves the previous file intact.

#### Scenario: Failed save
- **WHEN** writing the new file fails
- **THEN** the original file is unchanged and the edit reports an error

#### Scenario: No temporary leftovers
- **WHEN** a save succeeds
- **THEN** no temporary file remains in the directory

### Requirement: Symlinks and permissions are preserved
The system SHALL keep a symbolic link as a link, write to the file it points to, and keep the file permissions of the saved file.
It SHALL also pick up external changes to the link target.

#### Scenario: Symlinked file
- **WHEN** an edit is saved to a path that is a symlink
- **THEN** the path is still a symlink and the target file holds the new content

#### Scenario: Permissions
- **WHEN** an edit is saved to a file with mode 0640
- **THEN** the saved file has mode 0640

#### Scenario: Change through the target
- **WHEN** another program modifies the file that the symlink points to
- **THEN** the change is reported

### Requirement: Read-only files
The system SHALL report a file the user cannot write as not writable, show its content and reject edits.

#### Scenario: Read-only file
- **WHEN** a file without write permission is opened and an edit is requested
- **THEN** the edit is rejected with a read-only error and the file is unchanged

### Requirement: Edits apply to the latest content
The system SHALL apply every edit to the content currently on disk, not to a stale copy, and SHALL write the result atomically.

#### Scenario: External change before edit
- **WHEN** another program appended a line and the system then edits a different line
- **THEN** the saved file contains the appended line and the edit

#### Scenario: External change during save
- **WHEN** the file changes between reading it for the edit and saving
- **THEN** the edit is applied again to the new content, and after three failed attempts it is rejected as a conflict with the file unchanged

#### Scenario: Unedited lines
- **WHEN** an edit is saved
- **THEN** all lines except the edited one are byte-identical to the disk content before the edit

### Requirement: Line relocation and conflicts
The system SHALL identify the line of an edit by its position and its expected content.
If the content at that position differs, it SHALL use the only line with that content, and otherwise reject the edit as a conflict.

#### Scenario: Line moved by another program
- **WHEN** another program inserted a line above the target line and the edit is requested with the old position
- **THEN** the edit is applied to the target line at its new position

#### Scenario: Line gone
- **WHEN** another program removed or changed the target line
- **THEN** the edit is rejected as a conflict and the file is unchanged

#### Scenario: Ambiguous line
- **WHEN** the content at the old position differs and several lines have the expected content
- **THEN** the edit is rejected as a conflict
