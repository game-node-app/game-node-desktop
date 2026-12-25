# desktop-diary Specification

## Purpose

Keep one line of time for each game, with its sessions, achievements, captures, notes and copies of its
saves. Let the user write notes and correct sessions that were measured wrong.

## Requirements

### Requirement: The diary of a game
Each game of the library SHALL have a diary, with the newest entry first and grouped by day. It SHALL
hold the sessions of at least one minute that this computer saw, the unlocked achievements with a known
time, the captures and the notes. On Windows it SHALL also hold the copies of the saves. It SHALL show 30
entries at first and SHALL offer more.

#### Scenario: Open the diary
- **WHEN** the user opens the diary of a game with sessions, notes and achievements
- **THEN** they are on one page by day, with the totals of the game at the top

#### Scenario: Empty diary
- **WHEN** nothing is known about the game yet
- **THEN** the page says what will come here after the user plays

#### Scenario: Go back
- **WHEN** the user presses `Esc` or chooses Back
- **THEN** the page from before the diary shows again

### Requirement: What happened belongs to its session
An achievement, a capture or a copy of the saves from during a session, or up to 15 minutes after its end,
SHALL show in the card of that session. Others SHALL share a card with those of the same kind and day.

#### Scenario: Unlock in a session
- **WHEN** an achievement was unlocked during a session
- **THEN** it is in the card of that session

#### Scenario: Unlock on another computer
- **WHEN** the store dates an achievement on a day without a session here
- **THEN** it has its own card on that day

### Requirement: Notes
The user SHALL be able to write a note in the diary, to change its text and to delete it. A changed note
SHALL keep its time. After a deletion the app SHALL offer Undo, which puts the note back at its old time.
Notes SHALL be kept on this computer for the account, and SHALL NOT be sent to GameNode.

#### Scenario: Write a note
- **WHEN** the user writes a text and saves it
- **THEN** the note is in the diary at the present time, also after a restart

#### Scenario: Undo a deletion
- **WHEN** the user deletes a note and chooses Undo
- **THEN** the note is back at its old place

#### Scenario: Only spaces
- **WHEN** the field of a new note has no text
- **THEN** it cannot be saved

### Requirement: Correct the length of a session
The user SHALL be able to change the length of a finished session in hours and minutes. The start SHALL
stay. The app SHALL refuse a length of zero, one over 24 hours, an end in the future and an end after the
start of the next session of the game, and SHALL say why.

#### Scenario: Game was left open
- **WHEN** the user changes a session of nine hours to two hours
- **THEN** its end moves, and the diary, Home and the summary follow at once

#### Scenario: Next session in the way
- **WHEN** the new end would be after the start of the next session of the same game
- **THEN** the session cannot be saved, and the window tells when the next session starts

#### Scenario: Running session
- **WHEN** a session still runs
- **THEN** the diary offers no correction for it

### Requirement: Delete a session
The user SHALL be able to delete a finished session. The app SHALL offer Undo for the last deleted one.
Undo SHALL change nothing when another session of the game took that time.

#### Scenario: Delete and undo
- **WHEN** the user deletes a session and chooses Undo
- **THEN** the session is back with its start and its end, and the totals follow

### Requirement: The total of a store does not follow
When the counter of a store gives the total play time of a game, a correction SHALL change only the
sessions on this computer. The app SHALL say so where the user corrects or deletes a session.

#### Scenario: Store counts the time
- **WHEN** the user opens a session of a game whose store counts the time
- **THEN** the window says that the total comes from that store and does not change

### Requirement: Go back to a save
On Windows, a copy of the saves in the diary SHALL offer the way back to it. It SHALL open the preview of
the restore and SHALL NOT restore at once. While the game runs, the way SHALL be off.

#### Scenario: Older save
- **WHEN** the user chooses Go back to this save
- **THEN** the save window opens with the preview of that copy

#### Scenario: Linux
- **WHEN** a diary opens on Linux
- **THEN** it has no copies of saves and no button for them

### Requirement: The diary is about this computer
The diary SHALL show the total play time without the time of other computers. It SHALL read captures and
achievements only while its page is open, and SHALL say while it still looks for captures.

#### Scenario: Other computers
- **WHEN** another computer of the account measured time for the same game
- **THEN** the total in the diary does not have that time
