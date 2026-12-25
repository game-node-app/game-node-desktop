# desktop-sync Specification

## Purpose

Give the user one switch, "Sync with GameNode", that decides whether what GameNode Desktop learns on this PC (play time and favourites) is sent to their GameNode account, and keep the app fully usable when it is off.

## Requirements

### Requirement: Sync with GameNode setting
Settings SHALL offer a "Sync with GameNode" switch. It SHALL be on by default, SHALL take effect immediately and SHALL be kept across restarts. It SHALL be a setting of this PC, not of the GameNode account.

#### Scenario: Default
- **WHEN** a user opens Settings on a fresh installation
- **THEN** "Sync with GameNode" is on

#### Scenario: Turn it off
- **WHEN** the user turns "Sync with GameNode" off and restarts the application
- **THEN** the switch is still off and no playtime is sent

### Requirement: What leaves the PC while sync is off
While sync is off, the application SHALL NOT send store totals, measured totals or favourite changes
to GameNode, and what is already there SHALL stay. It SHALL still send what sign-in, matching, suggestions, search,
covers, reading the GameNode library and collections, and the actions the user confirms need. Play
time and favourites SHALL keep being kept on this PC.

#### Scenario: Play with sync off
- **WHEN** the user plays a matched Steam game while sync is off
- **THEN** no playtime request is sent, and the game's total is kept locally

#### Scenario: Measured time with sync off
- **WHEN** the user plays a matched game without a store counter while sync is off
- **THEN** its measured time is kept on this PC, and the total that GameNode already has is neither
  changed nor withdrawn

#### Scenario: Matching still works
- **WHEN** sync is off and a scan finds a new game
- **THEN** GameNode is still asked for its match and cover

#### Scenario: Turn sync back on
- **WHEN** the user turns sync on after playing with it off
- **THEN** totals that changed meanwhile are submitted

#### Scenario: Favorite with sync off
- **WHEN** the user favorites a game while sync is off
- **THEN** no favorite request is sent and the star stays filled locally

#### Scenario: Turn sync on after favoriting
- **WHEN** the user turns sync on after favoriting games with it off
- **THEN** the pending favorite changes are sent

#### Scenario: Status column with sync off
- **WHEN** sync is off and the session is verified
- **THEN** the user's GameNode library is still read so statuses and collections are shown, and a batch status change the user confirms is sent

### Requirement: Sync is explained on first use
After the first successful sign-in on this PC, the application SHALL show once what "Sync with
GameNode" sends and what stays on this PC, that it is on, and where to turn it off. It SHALL offer
keeping it on or turning it off there. Until it is dismissed it SHALL open again the next time the
window opens, and no play time and no favourite SHALL be sent before that.

#### Scenario: First sign-in
- **WHEN** a user signs in for the first time on this PC
- **THEN** the window explains Sync with GameNode, listing what is sent and what stays on this PC, with a way to keep it on or turn it off

#### Scenario: What the explanation says
- **WHEN** the explanation is open
- **THEN** it lists as sent the play time that stores count, the total time measured for games without
  a store counter, the detected games with their matches, and favourites
- **AND** it lists as staying on this PC single play sessions, save files, install paths and
  executables

#### Scenario: Nobody is signed in
- **WHEN** a guest uses the application
- **THEN** the explanation is not shown and no play time or favourite is sent

#### Scenario: Turn sync off from the explanation
- **WHEN** the user chooses Turn sync off in the explanation
- **THEN** sync is turned off as if from Settings, the explanation is dismissed, and nothing pending is sent

#### Scenario: First start is in the background
- **WHEN** GameNode is installed, signed in, and then starts at login in the background before the explanation was ever shown
- **THEN** playtime is recorded locally but not sent until the explanation has been shown in the window and dismissed

#### Scenario: Already explained
- **WHEN** the user dismissed the explanation and signs in again later, as the same or another account
- **THEN** the explanation is not shown again

#### Scenario: Favorite before the explanation
- **WHEN** the user favorites a game before dismissing the explanation
- **THEN** the favorite is kept locally and sent after the explanation is dismissed

### Requirement: Sync now and last sync summary
Settings SHALL show the last completed sync: how long ago it ran, how many games have a total accepted by GameNode, how many stores contributed, and how many totals are still held or "no errors". "Sync now" SHALL rescan the library and submit every held total at once, measured totals included, under the rules of automatic submission. It SHALL be unavailable while sync is off, without a verified session, or while a pass is running.

#### Scenario: Sync now
- **WHEN** sync is on, the session is verified, two Steam totals are held after an offline period, and the user activates "Sync now"
- **THEN** the library is rescanned, both totals are submitted, the button shows progress until the pass ends, and the summary updates to the new time with no pending totals

#### Scenario: Measured totals
- **WHEN** the total of a DRM-free game is held and the user activates "Sync now"
- **THEN** that total is submitted in the same pass and counts in the summary

#### Scenario: Sync is off
- **WHEN** "Sync with GameNode" is off
- **THEN** the last sync row says sync is off, "Sync now" is disabled, and nothing is sent

#### Scenario: Partial failure
- **WHEN** GameNode rejects one of the held totals during "Sync now"
- **THEN** the summary shows one pending total, the accepted totals are recorded, and the rejected total is retried at the next opportunity

#### Scenario: Never synced
- **WHEN** no pass has completed for the signed-in account
- **THEN** the last sync row says "Never synced"
