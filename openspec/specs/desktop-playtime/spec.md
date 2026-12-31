# desktop-playtime Specification

## Purpose

Record how long the user plays each detected game, whichever way it was started, and turn that into
GameNode play time: the total of the store where its plugin has a counter, and the total of the
measured sessions everywhere else.

## Requirements

### Requirement: Detect running games from install folders

While a library is open, of an account or of a guest, an installed store entry SHALL be running while a process
runs inside its install folder. A DRM-free entry SHALL instead need a configured or recognised
gameplay executable inside its registered folder; installers, uninstallers, crash reporters and
launchers SHALL NOT count as play. Paths SHALL follow the case rules of the system and respect folder
boundaries, and one executable SHALL be given to at most one entry, the deepest match winning.

#### Scenario: Game started outside GameNode
- **WHEN** the user starts an installed Steam game from Steam itself or from a desktop shortcut
- **THEN** the application marks that entry as running within a few seconds, without its window being
  open

#### Scenario: Similar folder names
- **WHEN** a process runs from `D:\Games\Portal 2 Mods\tool.exe` and an entry's folder is
  `D:\Games\Portal 2`
- **THEN** that entry is not marked as running

#### Scenario: Several processes of one game
- **WHEN** a game runs a launcher process and a game process from its folder, and the launcher exits
  first
- **THEN** the entry stays running until the last of its processes exits

#### Scenario: Uninstaller in the game folder
- **WHEN** only an uninstaller, a crash reporter or an updater runs inside a DRM-free game's folder
- **THEN** no play session starts and no automatic save backup is triggered

#### Scenario: Two entries could claim one process
- **WHEN** two registrations could claim the same process
- **THEN** one of them takes it, so that no play time and no backup counting is doubled

### Requirement: Exits are found from the process listing

The application SHALL list the processes every two seconds while a game runs, every five seconds
while the window is open, and every ten seconds while it is in the tray. A game SHALL be running while a process of it appears in the listing,
and its session SHALL end at the last time that process was seen. A DRM-free game SHALL wait ten
seconds after its last process before the session ends, so that a launcher that restarts the game
keeps one play period.

#### Scenario: Game exits between listings
- **WHEN** the last process of a running game exits
- **THEN** the entry stops being running at the last listing that saw it, and the session ends then

#### Scenario: Process identity is reused
- **WHEN** a game process exits and the system reuses its process id for another program
- **THEN** the other program is not counted as the game

#### Scenario: A failed listing
- **WHEN** a process listing fails
- **THEN** the entry is not declared finished because of that failure, and the application lists
  again after a short wait

#### Scenario: Nobody saw the game
- **WHEN** more than two minutes pass without a good listing, for example while the PC sleeps
- **THEN** that time does not count as play, and the session ends at the last listing that saw the
  game

#### Scenario: Missing parent
- **WHEN** the parent of a game process already ended and the last listing had given that process to
  an entry that still exists
- **THEN** the process keeps counting for that entry

### Requirement: Tracking belongs to the open library

The application SHALL track while a library is open: the one of a GameNode account, also when it is
not yet verified, or the one of a guest. Every session and every total SHALL belong to that library.
Signing out SHALL first end any open session at that moment. No account SHALL see, change or send
the sessions or totals of another account.

#### Scenario: Sign out during play
- **WHEN** the user signs out while a game is running
- **THEN** the open session ends at the sign-out time and stays with the first account

#### Scenario: Another account signs in
- **WHEN** a different GameNode account signs in on the same PC
- **THEN** the sessions of the first account are kept and are not visible to it

#### Scenario: Nobody is signed in
- **WHEN** the user plays a game without a GameNode account
- **THEN** the session is recorded in the guest library of this PC and nothing about it is sent

#### Scenario: The guest signs in
- **WHEN** an account signs in after play in the guest library
- **THEN** the sessions of the guest go to that account, next to the ones that it already has

### Requirement: Measured sessions

Every play period of every tracked game SHALL be recorded as a session with a unique id, the library
key, the start and the end, also when the counter of a store gives the play time. A session SHALL
start at the creation time of the first process seen, and SHALL NOT start before the tracking of
this library began. A session longer than 24 hours SHALL be split.

#### Scenario: Play a game of a store with a counter
- **WHEN** the user plays a game whose store has a counter, and Store is selected
- **THEN** a session is recorded for the diary and the summaries, and the shown play time is still
  the one of the store

#### Scenario: Play an unmatched game
- **WHEN** the user plays a game that has no GameNode match
- **THEN** a session is recorded with its library key and no match

#### Scenario: Start time before detection
- **WHEN** a game process was created 20 seconds before the next listing found it
- **THEN** the session starts at the process creation time

#### Scenario: Long session
- **WHEN** a game runs for 30 hours
- **THEN** the record holds a 24-hour session followed by one of 6 hours, with no gap and no overlap

### Requirement: Sessions survive an unexpected end

An open session SHALL be written when it starts and checked every minute while it runs. After the
application stops unexpectedly, its open sessions SHALL be closed at their last checkpoint the next
time the application starts.

#### Scenario: Power loss during play
- **WHEN** the PC loses power with a session open and the application starts again later
- **THEN** that session ends at its last checkpoint, and the time after the checkpoint is not counted

#### Scenario: Game still running after a restart
- **WHEN** the application restarts while the game keeps running
- **THEN** the old session is closed at its last checkpoint and a new session starts for the running
  game

### Requirement: Single sessions stay on this PC

No request SHALL carry a single session. For a game whose store has no counter, and for a DRM-free
game, only the total of its ended sessions SHALL go to GameNode, under the rules of measured play
time. The library SHALL show the sum of the sessions of an entry as its play time when its store has
no counter or while Internal is selected.

#### Scenario: Game without a store counter
- **WHEN** a matched DRM-free game is played twice, sync is on and the user agreed to it
- **THEN** GameNode gets one total with the first and the last play date, and no session

#### Scenario: Internal selected
- **WHEN** the user selects Internal and plays two Steam games
- **THEN** both entries show the sum of their sessions, and neither a store total nor a measured
  total of them is sent

#### Scenario: Nobody is signed in
- **WHEN** a guest plays a game
- **THEN** its play time is shown and no total is sent

### Requirement: A store with a counter gives the total

While the global Store preference is selected, for a store whose plugin has the `playtime.counter`
permission, the counter SHALL give the play time. The application SHALL read it after a game stops,
when the application starts, after each scan, and when a store account connects, and SHALL send the
total to GameNode as that store's source for the PC platform. The measured total of such a game
SHALL never be sent.

#### Scenario: Steam game exits
- **WHEN** a matched Steam game exits and its plugin has the counter
- **THEN** the application reads Steam's total for that game and sends it as the `steam` total, and
  the measured session stays on this PC

#### Scenario: Play from before installing GameNode
- **WHEN** the application starts for the first time and the counter already holds hours
- **THEN** that total is sent, including the play from before the application existed

#### Scenario: Counter of the account
- **WHEN** a store's counter needs the account session, as Epic's and GOG's do
- **THEN** it is read only while that account is connected

#### Scenario: Counter with and without an account
- **WHEN** a store's counter also works without an account, as Steam's does, and an account is connected
- **THEN** it is read with the session of that account, and without the session when the session is refused

### Requirement: A total is sent once per change

The application SHALL remember, per account, store and game, the total GameNode accepted, and SHALL
send a total only when it differs. A total SHALL wait while the game is unmatched, while the sync is
off, while the session is not verified or while GameNode is unreachable, and SHALL be sent at the
next opportunity. A library without an account SHALL send no total.

#### Scenario: Unchanged total
- **WHEN** a scan reads a total equal to the last accepted one
- **THEN** no request is sent

#### Scenario: Offline exit
- **WHEN** a game exits while GameNode is unreachable
- **THEN** its total is sent after GameNode is reachable again, at the next start, scan or game exit

#### Scenario: Game matched later
- **WHEN** an unmatched game with counted play is matched by the user
- **THEN** its total is sent for the chosen game

#### Scenario: Refused total
- **WHEN** GameNode refuses a total
- **THEN** the application tries again after five minutes and keeps the local value

### Requirement: Played dates go with the total

A total SHALL be sent with the first and the last played dates that the store gave. A first played
date that GameNode does not have yet SHALL be sent once, also when the total did not change.

#### Scenario: First played date found later
- **WHEN** GameNode accepted a total without a first played date and the store now gives one
- **THEN** the same total is sent once more with that date

### Requirement: Play time on Windows and Linux

Process tracking SHALL run on Windows and Linux from the same code. When the process listing is
unavailable, the application SHALL show no entry as running, record no session and keep working.

#### Scenario: Windows
- **WHEN** a library is open on Windows
- **THEN** installed games are tracked

#### Scenario: Linux
- **WHEN** the application runs on Linux
- **THEN** a game of a store with process rules is tracked by what its processes carry, and another
  game by its processes and folder

#### Scenario: Tracking unavailable
- **WHEN** the process listing cannot run
- **THEN** no entry is shown as running, no session is recorded, the status bar says that play time
  is not counted now, and the library still works

### Requirement: Global play time source preference

Settings SHALL offer a PC-wide Store (default) or Internal preference. Store SHALL show the counters
of the stores that have one. Internal SHALL show the measured sessions of all games and send no store
total. A game without a counter SHALL always show its measured sessions. A change SHALL apply at
once, SHALL NOT end a running session, and SHALL keep both histories.

#### Scenario: Default Steam source
- **WHEN** the user plays a Steam game with the default preferences
- **THEN** the shown play time is Steam's total

#### Scenario: Internal selected globally
- **WHEN** the user selects Internal and plays Steam and other games
- **THEN** all entries show their measured sessions and no store total is sent

#### Scenario: No store counter
- **WHEN** Store is selected and a store has no counter
- **THEN** its games show their measured sessions

#### Scenario: Changing during play
- **WHEN** the user changes the preference while a game is running
- **THEN** the shown play time follows the new source and the running session goes on

#### Scenario: Time of a store with a counter under Internal
- **WHEN** Internal is selected and a game of a store with a counter is played
- **THEN** the measured time of that game is not sent, so that GameNode does not count it twice

### Requirement: Steam games on Linux are known by their app id

On Linux a Steam game SHALL be found by the app id that its processes report, as the process rules
of the Steam plugin say, and SHALL NOT be found by an executable under its install folder. The id
MAY come from a parent process. A game without that evidence SHALL NOT be marked as running.

#### Scenario: A Proton game runs
- **WHEN** Wine processes run under a Proton folder and report the game's Steam app id
- **THEN** the game's entry is running and the Proton tool is not

#### Scenario: A native game runs under a runtime
- **WHEN** a native game and its runtime wrappers run
- **THEN** the game's entry is running and the runtime is not a running game

#### Scenario: The id comes from the parent
- **WHEN** a child process carries no app id but its parent reports the game's id
- **THEN** the parent chain gives the child to that game

#### Scenario: A Steam executable without an app id
- **WHEN** a process runs from a Steam game folder and no process reports an app id
- **THEN** that Steam game is not marked as running

### Requirement: One named program can stand for a game

When the record of a store game has the field `executable`, only a process of exactly that program,
and the programs that it starts, SHALL count for the game. An empty value SHALL mean that the program
is not known, and the game SHALL then have no tracked play time. Process rules SHALL come first on
Linux.

#### Scenario: Game in a shared folder
- **WHEN** a game of the Linux package manager is installed in `/usr/bin` and another program runs
  from that folder
- **THEN** the game is not marked as running

#### Scenario: The named program runs
- **WHEN** a process of the program in `executable` runs
- **THEN** the game is running and a session starts

#### Scenario: Program not known
- **WHEN** `executable` is present and empty
- **THEN** no process counts for the game, and no session is recorded

### Requirement: Only an observed exit starts an after-play backup

The application SHALL treat an observed end of the last process as the end of the play period, and
SHALL NOT treat a closed session, a checkpoint or a 24-hour split as an exit. Only the observed exit
SHALL start an after-play save backup, and it SHALL start once.

#### Scenario: Sign out during play
- **WHEN** the user signs out while the game keeps running
- **THEN** the session closes and no after-play backup is started

#### Scenario: Session split at 24 hours
- **WHEN** a session reaches 24 hours while the game runs
- **THEN** a new session starts and no after-play backup is started

### Requirement: Last played follows the selected source

The library SHALL show the last-played time from the selected source. With Store it SHALL be the
later of the date of the counter and the end of the latest session on this PC. With Internal it SHALL
be the end of the latest session, including the running one. Without a date it SHALL be unknown
rather than invented, and an account change SHALL clear it.

#### Scenario: Store last played
- **WHEN** Store is selected and the counter reports a later date than the last session on this PC
- **THEN** that date is used by the Last played sort and filter

#### Scenario: The counter is late
- **WHEN** Store is selected and a session on this PC ended after the date of the counter
- **THEN** last played is the end of that session

#### Scenario: Internal last played
- **WHEN** Internal is selected and the latest session ended at 18:00
- **THEN** last played is 18:00 and it follows the running session

#### Scenario: No date
- **WHEN** the selected source has no date for an entry
- **THEN** last played is unknown, the entry sorts last, and no last-played filter counts it

#### Scenario: Account change
- **WHEN** a different account signs in
- **THEN** the previous account's dates are gone before the new values load

### Requirement: The diary offers Play only when it works
The diary of a game SHALL offer Play under the same conditions as the detail pane. When Play is not
available, the button SHALL be disabled and the reason SHALL be near it.

#### Scenario: A game that is not installed
- **WHEN** the user opens the diary of a game that was uninstalled
- **THEN** Play is disabled, and the diary says that the game is not installed
