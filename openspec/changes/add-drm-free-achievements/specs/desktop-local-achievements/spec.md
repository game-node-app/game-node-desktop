# Spec Delta

## Purpose

Show the achievements that DRM-free games record in files on this computer, without a store account, and keep them on
this computer.

## ADDED Requirements

### Requirement: Achievements of a DRM-free game

The application SHALL read the achievements that a DRM-free game of the library keeps in files of a known layout on
this computer. It SHALL need no store account, no GameNode session and no setting of the game.

#### Scenario: A game with recorded achievements
- **WHEN** the user selects a DRM-free game whose files record 12 unlocked achievements
- **THEN** its details show the achievements section with these 12

#### Scenario: Guest
- **WHEN** the application is used without a GameNode account
- **THEN** the achievements of DRM-free games are read and shown in the same way

#### Scenario: Offline
- **WHEN** the computer has no network
- **THEN** the files are still read, and names and icons that were stored before are shown

### Requirement: A game without recorded achievements shows no section

A DRM-free game for which no achievement file was ever found SHALL show no achievements section, and SHALL NOT be
shown as a game with none unlocked.

#### Scenario: Nothing recorded
- **WHEN** a store has a public list of 40 achievements for a game, and no file on this computer records any for it
- **THEN** the details show no achievements section, and not 0 of 40

#### Scenario: A file without unlocks
- **WHEN** the achievement file of the game exists and records no unlock
- **THEN** the section shows that none is unlocked

### Requirement: The ids of the game

The application SHALL look for files with the store ids of the game, in this order: ids that the files of the game
name, also ids of other stores, ids that GameNode maps to its matched game, and ids of its entry in the list of save folders. An id SHALL be used
only for a store that the application knows.

#### Scenario: The game folder names the id
- **WHEN** a file in the game folder names a store id and GameNode maps the game to another one
- **THEN** the id of the game folder is tried first

#### Scenario: Id from GameNode
- **WHEN** the game folder names no id and the game is matched to a GameNode game
- **THEN** the ids that GameNode has for that game are used

#### Scenario: The match changes
- **WHEN** the user matches the game to another GameNode game
- **THEN** the ids are found again and the game is read again

#### Scenario: No id
- **WHEN** no source gives an id
- **THEN** only the folder of the game is searched

### Requirement: Where files are looked for

The application SHALL look in the known places of the user and of the system, below a folder named by an id of the
game, and in the folder of the game. For a Windows game that runs with Proton, the places SHALL be those inside its
prefix. It SHALL NOT scan disks or folders that do not belong to the game.

#### Scenario: Windows game with Proton
- **WHEN** a DRM-free Windows game on Linux keeps its achievements in the application data folder of its prefix
- **THEN** they are found there, and those of the same game in another prefix are not used

#### Scenario: Files in the game folder
- **WHEN** the achievement file is inside the folder of the game
- **THEN** it is found without an id

#### Scenario: Another game
- **WHEN** a known place has files for an id that is not one of the game
- **THEN** they are not used for it

#### Scenario: A list beside the game decides
- **WHEN** a known place has folders with numbers that nothing names, and the game folder has the list of its codes
- **THEN** only a file with all of these codes is used

### Requirement: The search is bounded

The search of a game folder SHALL be limited in depth, in number of folders and in time, and SHALL NOT follow a link out
of that folder. A search that reaches a limit SHALL use what it found until then.

#### Scenario: A very large game folder
- **WHEN** a game folder has a hundred thousand folders
- **THEN** the search ends at its limit and the window stays responsive

#### Scenario: Link to another disk
- **WHEN** a link in the game folder leads outside it
- **THEN** the search does not follow it

#### Scenario: The folder of the game is a shared one
- **WHEN** the folder of the game is the root of a disk, the home folder or a system folder
- **THEN** it is not searched, and the known places are still used

### Requirement: The content decides the layout

The application SHALL recognise an achievement file by its content. A file that is too large, damaged or of an unknown
layout SHALL NOT be used and SHALL NOT be shown as achievements.

#### Scenario: Known content in an unknown place of the game folder
- **WHEN** a file in the game folder has the name of an achievement file and a known layout
- **THEN** it is read, whatever its folder is called

#### Scenario: Same name, other content
- **WHEN** a file named like an achievement file holds other data
- **THEN** it is ignored

#### Scenario: The game is writing the file
- **WHEN** the file is incomplete at the moment of the read
- **THEN** the stored achievements stay as they are and the game is read again later

#### Scenario: A file without codes
- **WHEN** a file records only a checksum of each code and the store has a public list
- **THEN** the unlocked achievements are found in that list

### Requirement: Several files of one game

When several files record achievements for a game, the application SHALL join them: an achievement is unlocked when one
of them says so, with the earliest time that is known.

#### Scenario: Two files
- **WHEN** one file unlocks A and another unlocks A earlier and B
- **THEN** A has the earlier time, B is unlocked, and neither appears twice

#### Scenario: Unlock without a time
- **WHEN** a file records an unlock with no time, or with a time in the future
- **THEN** the achievement is unlocked and shows no date

### Requirement: Names, icons and the total

The application SHALL take names, descriptions, icons and the total from the public achievement list of a store that has the
id, as for a game of that store. When that list is not available, or does not have an achievement that is unlocked, the full
list in the files of the game SHALL be used when there is one. The public list SHALL be asked for in the
language of the application and SHALL need no sign-in. Its rarity SHALL be shown as for a store game.

#### Scenario: Files with codes only
- **WHEN** the files record only codes and the store has a public list
- **THEN** the list shows names, descriptions, icons and all the achievements, with 12 of 40 unlocked

#### Scenario: The files have a full list without icons
- **WHEN** the files of a game have a full list without icons, and the store has a public list with the same achievements
- **THEN** the list shows the names, icons and rarity of the store, with the unlocks of the files

#### Scenario: No answer from the store
- **WHEN** the application is offline, no list of the store is stored, and the files have the full list
- **THEN** the list shows the names and the total of the files

#### Scenario: Only games with files are asked about
- **WHEN** no achievement file was found for a game
- **THEN** no store is asked for its list

#### Scenario: Stored list
- **WHEN** a list was stored within the last seven days in the present language
- **THEN** it is used, and the store is not asked again

#### Scenario: A code that the list does not have
- **WHEN** the files unlock an achievement that the public list does not have
- **THEN** it is not counted in the total, and the list of the store is asked for again at most once a day

### Requirement: A list without a total

When no source gives the full list, the application SHALL show the unlocked achievements and their count, and SHALL show
no total, no percentage and no locked ones. Such a game SHALL NOT count as completed anywhere.

#### Scenario: No list
- **WHEN** the files unlock 12 achievements and no list is available
- **THEN** the details say that 12 are unlocked, without a total, and the full list has 12 rows

#### Scenario: Filter for completed games
- **WHEN** the library shows only games with all achievements
- **THEN** a game without a total is not among them

#### Scenario: The list comes later
- **WHEN** the store answers at a later read
- **THEN** the total, the names and the locked achievements appear

### Requirement: When local achievements are read

The application SHALL read the achievements of a DRM-free game when the user selects it or asks for a refresh, shortly
after it stops running, and in a paced pass after the application starts. The read SHALL run outside the interface
thread.

#### Scenario: The game ends
- **WHEN** a DRM-free game stops and its files have a new unlock
- **THEN** the details, the recap and the diary show it a short moment later

#### Scenario: Many games
- **WHEN** the library has hundreds of DRM-free games at the start
- **THEN** they are read a few at a time, after a selected one

#### Scenario: During play
- **WHEN** the game is running
- **THEN** its files are not watched, and no notice of an unlock is shown

### Requirement: Local achievements are private

The application SHALL store these achievements on this computer for the open library. It SHALL NOT send them, their
counts or the paths of files to GameNode or to a store. Only the copies of the saves may take the files to the user's own cloud. A question about ids or a list SHALL carry only the number of
the game and the language.

#### Scenario: List of a store
- **WHEN** the public list of a store is asked for
- **THEN** the request has the id of the game and the language, and no account, unlock or file name

#### Scenario: Another library
- **WHEN** another GameNode account opens its library
- **THEN** it does not show the stored achievements of the first one

### Requirement: Stored achievements survive missing files

An unlock that was read once SHALL stay, also when a later read finds no file, fails or finds the achievement locked.
Removing the game from the library SHALL delete its stored achievements.

#### Scenario: The prefix was deleted
- **WHEN** the achievement files of a game are gone after they were read once
- **THEN** its achievements stay visible with the time of the last good read

#### Scenario: An older save is restored
- **WHEN** a restore brings back an achievement file with fewer unlocks
- **THEN** the achievements that were read before stay unlocked, with their times

#### Scenario: The game is removed
- **WHEN** the user removes the DRM-free game from the library
- **THEN** its stored achievements are deleted, and the files on the disk stay

### Requirement: Reading changes nothing

Reading local achievements SHALL NOT create, change or delete a file outside the data folder of the application, and
SHALL NOT start, change or enter the process of a game.

#### Scenario: After a read
- **WHEN** the achievements of a game were read
- **THEN** the folder of the game, its prefix and its achievement files are the same as before

### Requirement: The user can stop the reading

The reading SHALL be a plugin that comes with the application and that the user can stop. While it is stopped, no file is
read, no store is asked for a list of a DRM-free game, and stored achievements stay visible.

#### Scenario: Stopped
- **WHEN** the user stops the plugin and then plays a DRM-free game
- **THEN** nothing is read after the game, and the achievements from before are still shown
