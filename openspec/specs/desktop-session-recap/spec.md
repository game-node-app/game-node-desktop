# desktop-session-recap Specification

## Purpose

After a game closes, show the user what the session was: its length, its achievements and its captures.
Let the user set the status and the rating of the game while it is still fresh.

## Requirements

### Requirement: A recap after a session
When a game that ran for at least five minutes closes, the app SHALL make a recap of the session, and
SHALL offer it in a notification of the system and in the window. It SHALL NOT open the recap by itself.
A time that nobody saw, such as while the computer slept, SHALL NOT count.

#### Scenario: Long session
- **WHEN** a game closes after 65 minutes
- **THEN** a notification names the game and 1 h 5 min, and a click on it opens the recap

#### Scenario: Short session
- **WHEN** a game closes after four minutes
- **THEN** the session is kept, and no recap is offered

#### Scenario: Hidden game
- **WHEN** a hidden game closes
- **THEN** no recap is offered

### Requirement: The recap can be turned off
Settings SHALL have a preference for the recap after a session. While it is off, no recap SHALL be made
or offered, and the sessions SHALL still be kept.

#### Scenario: Preference off
- **WHEN** the user turned the recap off and plays for an hour
- **THEN** no notification and no recap come, and the session is in the diary

### Requirement: One recap at a time
The app SHALL keep an open recap until the user closes it, and SHALL offer the recap of a later session
after it. A recap that was not opened SHALL give way to a newer one. Recaps SHALL be kept only while the
app runs, and SHALL go away when the account changes.

#### Scenario: Second game while reading
- **WHEN** another session ends while the user reads a recap
- **THEN** the open recap stays, and the new one is offered after it closes

#### Scenario: Sign-out
- **WHEN** the user signs out
- **THEN** the recaps of that account are gone

### Requirement: Achievements of the session
For a store with achievements and a connected account, the recap SHALL show those that were unlocked
during the session, and the count of the total. It SHALL say while it still looks for them, for at most
five minutes. An achievement that the store dates up to two minutes after the end SHALL count.

#### Scenario: Store answers late
- **WHEN** the store tells a new achievement shortly after the game closed
- **THEN** the achievement comes into the recap that is already open

#### Scenario: No achievement
- **WHEN** the store answered and nothing was unlocked in the session
- **THEN** the recap says that there are no achievements in this session

#### Scenario: Store without achievements
- **WHEN** the store of the game has no achievements
- **THEN** the recap has no part for them

### Requirement: Play time in the recap
The recap SHALL show the length, the start and the end of the session. It SHALL show the total play time
only when the known total already holds the session.

#### Scenario: Counter is behind
- **WHEN** the known total of the store is smaller than the session
- **THEN** the recap shows no total

### Requirement: Captures in the recap
An open recap SHALL show the pictures of the screen that were made during the session. A click SHALL open
one in the system. The recap SHALL offer to open their folder and to send some to GameNode, as the
captures specification says.

#### Scenario: Session with captures
- **WHEN** the user made five captures in the session and opens the recap
- **THEN** the recap says 5 captures and shows the first four

### Requirement: Status and rating
For a matched game in the user's GameNode library, the recap SHALL let the user pick a status and a
rating. A pick SHALL be sent only with Save or with the button that leads to the diary, and only when it
differs from the saved value. Closing the recap in another way SHALL send nothing.

#### Scenario: Save both
- **WHEN** the user picks Finished and 4.5 stars and chooses Save
- **THEN** both go to GameNode, and the text of the user's review stays

#### Scenario: Close without saving
- **WHEN** the user picks a rating and presses `Esc`
- **THEN** nothing is sent

#### Scenario: Nothing changed
- **WHEN** the user picks nothing
- **THEN** the button says Done and sends nothing

### Requirement: When nothing can be saved
The recap SHALL say why the status and the rating cannot be saved, for example without an account,
or for a game without a match. Offline, it SHALL save both on this computer for later when the library entry is
known. For a matched game outside the user's GameNode library, it SHALL
offer to add the game first.

#### Scenario: No account
- **WHEN** nobody is signed in and the recap opens
- **THEN** it shows the session and says that saving needs an account

#### Scenario: Offline
- **WHEN** the user saves a status and a rating for a known library game while GameNode cannot be reached
- **THEN** both show at once and go to GameNode later

#### Scenario: Game not in the library
- **WHEN** the game is matched and not in the user's GameNode library
- **THEN** the recap offers Add to GameNode in place of the status and the rating

### Requirement: Copy a picture of the session
On Windows and Linux, the recap SHALL offer to copy a picture of the session to the clipboard, with the game, the
time and the achievements. The window SHALL stay usable while the picture is made, and the app SHALL say
whether it worked. On Linux, the app SHALL place the PNG picture on the Wayland or X11 clipboard directly from
the running window, falling back to `wl-copy` on Wayland and `xclip` on X11 when the window cannot set the
clipboard.

#### Scenario: Copy on Windows or Linux
- **WHEN** the user chooses Copy image
- **THEN** the picture is in the clipboard, and a message says that it can be pasted
