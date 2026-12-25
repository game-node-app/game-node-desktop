# Spec Delta

## ADDED Requirements

### Requirement: Long copies and restores are not cut
A copy of saves SHALL be allowed to run for at least two hours. The application SHALL NOT stop a restore
that has begun to write because of its duration. A copy that is stopped SHALL leave the earlier copies
usable.

#### Scenario: Large saves
- **WHEN** the copy of a game's saves needs twenty minutes
- **THEN** the copy ends and appears in the history

#### Scenario: A copy that hangs
- **WHEN** the backup program does not end within the limit of a copy
- **THEN** the job fails, the earlier copies stay usable, and the next copy can start

### Requirement: A restore that fails halfway says so
When a restore fails after it began to write, the application SHALL say that only part of the saves was
restored and that the former saves are in the backup history. The history SHALL mark that copy as the
recovery copy. A failure before the first write SHALL NOT claim that saves changed.

#### Scenario: The backup program ends during the write
- **WHEN** the backup program stops after it replaced some save files
- **THEN** the user reads that only part was restored, and the history shows the copy of the former saves
  with its reason

#### Scenario: Failure before the write
- **WHEN** the preview of the restore fails
- **THEN** the user reads the reason of that failure and all saves are as before
