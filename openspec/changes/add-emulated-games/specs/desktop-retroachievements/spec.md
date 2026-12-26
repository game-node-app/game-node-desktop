# Spec Delta

## Purpose

Tell which RetroAchievements game a file is, and show the progress of the user in it. The progress comes from the
RetroAchievements connection of the GameNode account, so that the user sets nothing up in the app.

## ADDED Requirements

### Requirement: Recognise a game by its contents
For a console that RetroAchievements supports, the app SHALL make the hash of a game file with the rules of
RetroAchievements and compare it on this computer with the table of the console. A hash SHALL be made once for a file and
again only when its size or time changed.

#### Scenario: Known file
- **WHEN** the hash of a file is in the table of its console
- **THEN** the game has that RetroAchievements id, whatever its file name is

#### Scenario: Unknown file
- **WHEN** no table has the hash
- **THEN** the game stays in the library, is matched by title, and shows no achievements

#### Scenario: File without a hash
- **WHEN** no hash can be made from a file, because it is damaged or is not what its name says
- **THEN** it counts as unknown without an error, and it is not read again until it changes

### Requirement: Every format is recognised
For a console that RetroAchievements supports, each file format that the app accepts as a game SHALL give the same hash as the
plain game. This SHALL NOT depend on the emulator that the user has.

#### Scenario: Dolphin formats
- **WHEN** the same GameCube or Wii disc is there as `.iso`, `.rvz`, `.wia`, `.gcz`, `.wbfs` or `.ciso`
- **THEN** each file has the same RetroAchievements id and the same achievements

#### Scenario: Other compressed discs
- **WHEN** the game is a `.chd`, `.cso`, `.zso`, `.gz`, `.ecm` or PlayStation `.pbp` file
- **THEN** its hash is that of the plain image

#### Scenario: Cartridge in an archive
- **WHEN** a `.zip` or `.7z` file has one cartridge game
- **THEN** its hash is that of the game inside

### Requirement: Reading files does not disturb
Hashes SHALL be made in a separate program with one file at a time. It SHALL wait while a game runs and end when there is
no work. A file that makes it fail or takes longer than two minutes SHALL be skipped, and the others SHALL go on.

#### Scenario: Damaged file
- **WHEN** a damaged image makes the program end
- **THEN** the app and its library go on, that file counts as unknown, and the next file is read

#### Scenario: Game starts
- **WHEN** a game starts while 300 files wait
- **THEN** no new file is read until the game ends

#### Scenario: Nothing to do
- **WHEN** all files have their hash
- **THEN** the program does not run

### Requirement: Hashes stay on this computer
The app SHALL download the table of a console from GameNode only while the user has games for that console, and SHALL ask
for changes at most once a week. It SHALL send no hash, no file name and no list of the files.

#### Scenario: New console
- **WHEN** the user adds the first Mega Drive folder
- **THEN** the table for Mega Drive is downloaded, and no other one

#### Scenario: Offline
- **WHEN** GameNode cannot be reached and a table is here
- **THEN** new files are recognised with that table

#### Scenario: No table yet
- **WHEN** GameNode cannot be reached and there is no table for the console
- **THEN** games are matched by title, and the table is asked for again later

### Requirement: GameNode gives the tables and the progress
The GameNode server SHALL give the table of hashes of a console and the progress of the signed-in user in one game. It SHALL ask
RetroAchievements for the table of a console at most once a day. These requests are made in the GameNode server with this change.

#### Scenario: Nothing new
- **WHEN** the app asks again for a table that did not change
- **THEN** the server says so without sending the table

#### Scenario: RetroAchievements does not answer
- **WHEN** the server has an older table and RetroAchievements does not answer
- **THEN** the app gets the older table

### Requirement: Progress comes from the GameNode connection
The achievements of an emulated game SHALL come from GameNode, for the RetroAchievements account that is connected there.
The app SHALL NOT ask for a RetroAchievements user name, password or API key.

#### Scenario: Connected
- **WHEN** a signed-in user with a connected account selects a recognised game
- **THEN** its achievements show with name, description, points, rarity, icon and the time of each unlock

#### Scenario: Not connected
- **WHEN** the GameNode account has no RetroAchievements connection
- **THEN** the section says so and offers to open the connections page of GameNode in the browser

#### Scenario: Guest
- **WHEN** nobody is signed in
- **THEN** the section offers to sign in to GameNode, and playing works as before

### Requirement: Progress is read for few games
The app SHALL ask for the progress of one game at a time: a selected game whose list is older than an hour, and a game that
just ended. It SHALL NOT read the progress of the whole library in the background. When GameNode asks to wait, the saved
list SHALL stay visible and the app SHALL try again later.

#### Scenario: Game ends
- **WHEN** a recognised game ends after three unlocks
- **THEN** its list is read, and the recap shows the three achievements

#### Scenario: Large library
- **WHEN** the library has 2,000 recognised games
- **THEN** no request for progress is made until the user selects or plays one of them

#### Scenario: Too many requests
- **WHEN** GameNode or RetroAchievements asks to wait
- **THEN** the saved achievements stay with the time of their last update

### Requirement: Saved progress belongs to one account
Saved achievements SHALL belong to the GameNode account and to the RetroAchievements account that the answer names. When the
connected account changes or is disconnected, the saved list of the former one SHALL be deleted. A failure or a missing
connection to the server SHALL NOT delete it.

#### Scenario: Another account
- **WHEN** an answer names another RetroAchievements account than the saved lists
- **THEN** the saved lists are deleted before the new one shows

#### Scenario: Offline
- **WHEN** there is no connection
- **THEN** the achievements that were read before are shown

### Requirement: The emulator awards achievements
The app SHALL NOT unlock achievements, watch the memory of a game or change the RetroAchievements settings of an emulator.
The list SHALL offer to open the page of the game on RetroAchievements.

#### Scenario: Emulator not signed in
- **WHEN** the user plays with an emulator that has no RetroAchievements sign-in
- **THEN** play time counts here, and the list shows no new unlock

#### Scenario: Open the page
- **WHEN** the user chooses to open the game on RetroAchievements
- **THEN** the browser opens the page of that game
