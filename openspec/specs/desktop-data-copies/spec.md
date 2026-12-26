# desktop-data-copies Specification

## Purpose

Protect the data of the app itself, such as sessions, notes, matches, folders and settings, with copies on
this computer, and give the user a safe way back to one of them. The saves of games are not part of this.

## Requirements

### Requirement: When a copy is made
The app SHALL make a copy of its data once a day while it runs, before a new version changes the form of the
data, before the user goes back to another copy, and when the user asks. The daily copy SHALL wait until the
start is over.

#### Scenario: Daily copy
- **WHEN** the app runs and the last daily copy is older than a day
- **THEN** a new one is made in the background

#### Scenario: Other work during the check
- **WHEN** a daily copy, or one that the user asked for, is being read back
- **THEN** the app saves and reads its data without a wait for the end of that check

#### Scenario: Copy by hand
- **WHEN** the user chooses Make a copy now
- **THEN** a copy is made, and a message says so

### Requirement: No update of the data without a copy
When a new version of the app must change the form of the saved data, it SHALL first make a copy. When that is
not possible, it SHALL leave the data as it is, SHALL save nothing in that run, and SHALL tell the user.

#### Scenario: Disk is full
- **WHEN** a new version starts and there is no room for the copy
- **THEN** the data keeps its old form, and a message asks the user to free space and to start again

#### Scenario: Copy can be made
- **WHEN** a new version starts and the copy works
- **THEN** the data gets the new form, and the copy stays in the old one

### Requirement: Only good copies count
A copy SHALL be listed only after it was read back and found without damage. A copy that cannot be made SHALL
leave no file behind and SHALL NOT change the data. When a daily copy finds damaged data, the app SHALL tell
the user once and not at each new try.

#### Scenario: Damaged data
- **WHEN** the daily copy finds that the data is damaged
- **THEN** no copy is made, the older copies stay, and one message tells the user

#### Scenario: The app stops during a copy
- **WHEN** the app ends before a copy is complete
- **THEN** the half copy is not offered, the older copies stay, and the next start removes the half copy

### Requirement: How many copies stay
The app SHALL keep the five newest daily copies, five made by the user and two from before an update. It SHALL
also keep the daily copy with the most sessions. A copy from before a restore SHALL stay for at least 30 days.
The app SHALL NOT delete other files in the folder of the copies.

#### Scenario: Almost empty data
- **WHEN** the data was started again and a week of daily copies has few sessions
- **THEN** the older daily copy with the most sessions is still there

#### Scenario: Several restores
- **WHEN** the user goes back to six copies, one after the other, on one day
- **THEN** the data from before the first restore is still in the list

### Requirement: Show the copies
Settings SHALL show when the last copy was made, and SHALL offer to make one, to go back to one and to open
their folder. The list SHALL tell for each copy its time, its number of sessions, its size and its reason.
It SHALL say that sign-ins are not in the copies.

#### Scenario: List
- **WHEN** the user opens the list
- **THEN** the newest copy is first, for example with 120 play sessions, its size and Daily copy

### Requirement: Go back to a copy
The app SHALL ask before it goes back to a copy, and SHALL say that later changes are lost. It SHALL first
make a copy of the present data. After the change the app SHALL start again. The sign-ins SHALL stay as they
are. A copy that is still being checked SHALL end first.

#### Scenario: Restore
- **WHEN** the user chooses a copy of yesterday and confirms
- **THEN** the present data is copied, the data of yesterday takes its place, and the app starts again

#### Scenario: Changes on their way
- **WHEN** the app still wants to save a change after the data was replaced
- **THEN** that change does not go into the restored data

#### Scenario: The app cannot start itself
- **WHEN** the data was replaced and the app cannot start itself again
- **THEN** a message asks the user to close the app and to open it, and says that nothing is kept until then

### Requirement: A restore is whole or nothing
A copy that is damaged, does not fit on the disk or is from a newer version SHALL change nothing, and the app
SHALL say why. When the app stops during a restore, the next start SHALL either finish it or go on with the old
data.

#### Scenario: Copy of a newer version
- **WHEN** the user chooses a copy that a newer version made
- **THEN** the data stays as it was, and the message says to update the app

#### Scenario: Copy of an older version
- **WHEN** the user goes back to a copy with an older form
- **THEN** the data gets the present form, and the copy itself does not change

#### Scenario: Power cut
- **WHEN** the computer stops while the files change places
- **THEN** the next start finds complete data and leaves no half change

### Requirement: Data that cannot be read is never deleted
When the saved data cannot be read, or is gone although copies exist, the app SHALL save nothing in that run and
SHALL offer the copies. The unreadable file SHALL stay in the data folder, under another name after a restore or
an empty start. The app SHALL NOT delete it.

#### Scenario: Broken file
- **WHEN** the data file is broken at the start
- **THEN** a message says so and offers to restore a copy or to start with empty data, and the file does not
  change

#### Scenario: File is gone
- **WHEN** the data file is missing and there are copies
- **THEN** the app does not begin as if it were new, and offers the copies

### Requirement: Start with empty data
The app SHALL offer to start with empty data only when the saved data cannot be read, and only after a question.
The copies and the unreadable file SHALL stay. The app SHALL then start again.

#### Scenario: Empty start
- **WHEN** the data cannot be read and the user confirms the empty start
- **THEN** the app starts again with empty data, and the old file is still in the data folder

#### Scenario: Data can be read
- **WHEN** the saved data is in order
- **THEN** Settings does not offer an empty start
