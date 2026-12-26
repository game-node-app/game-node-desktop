# Spec Delta

## Purpose

Bring the console games of this computer into the library, and start each one with the emulator that the user has. This
covers the known and the added emulators, the game folders, the identity of an emulated game, and what comes over from
other programs.

## ADDED Requirements

### Requirement: Emulators are data
The app SHALL describe each known emulator with a definition: its name, programs, usual places, consoles, file
extensions and start arguments for each system. The engine, the contract and the screens SHALL have no rule for one named
emulator. No emulator SHALL need a process of its own in GameNode.

#### Scenario: Known emulators
- **WHEN** the user opens the list of emulators on Windows or Linux
- **THEN** RetroArch, DuckStation, PCSX2, PPSSPP, Dolphin, Ryujinx, Eden and Citron are known

#### Scenario: Another emulator later
- **WHEN** a definition with the existing fields is added to the data file
- **THEN** the app finds and starts that emulator without another change

### Requirement: Find installed emulators
The app SHALL look for the known emulators in the usual places of their definitions, when it starts and when the user
asks. On Linux this SHALL include programs in `PATH`, Flatpak and AppImage files. An emulator that is not found SHALL NOT
be an error. The search SHALL NOT start any emulator.

#### Scenario: Flatpak
- **WHEN** PCSX2 is installed as a Flatpak
- **THEN** it is listed as found and can start games

#### Scenario: Two copies
- **WHEN** the same emulator is found in two places
- **THEN** both are listed with their place, and the first one in the order of the definition is used until the user
  chooses the other

#### Scenario: Emulator removed
- **WHEN** the program of an emulator is gone
- **THEN** the emulator shows that it is not available, and the choices of the user for it are kept

### Requirement: Choose the program of an emulator
The user SHALL be able to choose a program with the file window of the system. When its file name fits a definition, the
app SHALL use that definition. A chosen program SHALL stay chosen after a new search.

#### Scenario: Portable emulator
- **WHEN** the user chooses `D:\Emu\duckstation-qt-x64-ReleaseLTCG.exe`
- **THEN** it is added as DuckStation, with its consoles and arguments filled in

#### Scenario: Unknown program
- **WHEN** no definition fits the chosen program
- **THEN** the form for another emulator opens with the program filled in

### Requirement: Add another emulator
The user SHALL be able to add an emulator with a name, a program, one or more consoles, file extensions and arguments.
The arguments SHALL have the place of the game file, `{game}`, exactly once. The user SHALL be able to edit and remove
such an emulator.

#### Scenario: Arguments without the game
- **WHEN** the user saves arguments without `{game}`
- **THEN** the form says what is missing and saves nothing

#### Scenario: Remove an emulator that is in use
- **WHEN** the user removes an emulator that is the choice of a console or of a game
- **THEN** the next available emulator for that console is used, and the games and their play time stay

### Requirement: Cores of RetroArch
For an emulator whose definition has cores, the app SHALL find the installed cores and offer one choice for each core
that plays a console. A console without an installed core SHALL NOT be offered for that emulator.

#### Scenario: Core not installed
- **WHEN** RetroArch is found without a core for Super Nintendo
- **THEN** RetroArch is not offered for Super Nintendo games

#### Scenario: Two cores
- **WHEN** two installed cores play Super Nintendo
- **THEN** both can be chosen by name, and the first one in the definition is the default

### Requirement: Game folders have a console
The user SHALL add game folders with the folder window of the system and give each one a console. The app SHALL propose
the console from the name of the folder. When the names of subfolders name consoles, it SHALL offer to add them all at
once, and the user SHALL confirm the list before it is saved.

#### Scenario: One folder
- **WHEN** the user adds a folder with the name `snes`
- **THEN** the console Super Nintendo is proposed and can be changed

#### Scenario: Folder with consoles
- **WHEN** the user adds a folder with the subfolders `ps2`, `gc`, `switch` and `notes`
- **THEN** the first three are offered with their consoles, and `notes` is not added

#### Scenario: Folder inside another
- **WHEN** a folder lies inside a folder that was added before
- **THEN** each game file belongs only to the deepest folder

### Requirement: Read the game folders
The app SHALL read the game folders on a worker when the library is scanned. A file SHALL become a game when its extension
belongs to the console. Links SHALL NOT lead the search out of the folder. The search SHALL read names and sizes, and the
contents only of the small text files that list the discs or tracks of a game. The app SHALL NOT change, move or rename a
game file.

#### Scenario: Tracks of a disc
- **WHEN** a folder has `Game.cue` and the two `.bin` files that it names
- **THEN** the library gets one game, which starts with `Game.cue`

#### Scenario: Several discs
- **WHEN** a folder has `Game (Disc 1).chd` and `Game (Disc 2).chd` without an `.m3u` file
- **THEN** the library gets one game, which starts with the first disc

#### Scenario: List of discs
- **WHEN** a folder has `Game.m3u` and the discs that it names, and an emulator of the console opens `.m3u`
- **THEN** the library gets one game, which starts with `Game.m3u`

#### Scenario: Very large folder
- **WHEN** a folder has more files than the limit of one search
- **THEN** the games found so far are kept, and the folder says that the search was not complete

### Requirement: A folder that cannot be read keeps its games
When a game folder cannot be read, the app SHALL keep its games in the library as not available, and SHALL show the state
of the folder. A failed or incomplete search SHALL NOT remove a game.

#### Scenario: Disk unplugged
- **WHEN** the disk of a game folder is not connected
- **THEN** its games stay with their match and play time, Play tells why it is not available, and they work again when the
  disk is back

### Requirement: The title comes from the file name
The title of a new game SHALL be its file name without the extension and without the parts in round or square brackets.
For a file `EBOOT.PBP` in a folder below the game folder, the name of that folder SHALL count instead. The region and the revision SHALL stay visible in the details. The user SHALL be able to change the title, and a new scan
SHALL keep that title.

#### Scenario: Article at the end
- **WHEN** the file is `Legend of Zelda, The - A Link to the Past (USA).sfc`
- **THEN** the title is `The Legend of Zelda - A Link to the Past`

#### Scenario: Name of a dump
- **WHEN** the file is `Chrono Trigger (USA) (Rev 1).sfc`
- **THEN** the title is `Chrono Trigger`, and the details show `USA` and `Rev 1`

#### Scenario: Downloaded PSP game
- **WHEN** the file is `Kobo Deluxe/EBOOT.PBP` in the game folder
- **THEN** the title is `Kobo Deluxe`

### Requirement: The identity survives a move
Each emulated game SHALL have a random id that depends on neither its path nor its match. When a file is gone and exactly
one new file for the same console has the same name and size, or the same RetroAchievements hash, the app SHALL treat it
as the same game.

#### Scenario: Folder moved
- **WHEN** the user moves a game to another game folder of the same console
- **THEN** the entry keeps its match, favorite, diary and play time

#### Scenario: File renamed
- **WHEN** the user renames a file whose hash is known, and no other new file has this hash
- **THEN** the entry keeps its history, and its title follows the new name unless the user set one

#### Scenario: Not clear
- **WHEN** two new files could be the missing game
- **THEN** no history is moved, both are new games, and the missing game stays as not available

### Requirement: Which emulator starts a game
A game SHALL start with the emulator chosen for that game, else with the one chosen for its console, else with the first
available emulator that opens its file. A choice that is not available SHALL NOT be replaced silently.

#### Scenario: Choice for one game
- **WHEN** PCSX2 is the choice for PlayStation 2 and the user chooses another emulator for one game
- **THEN** only that game starts with the other one

#### Scenario: Chosen emulator is gone
- **WHEN** the emulator chosen for a console is not available
- **THEN** Play is not available, says which emulator is missing and offers to choose another one

#### Scenario: No emulator
- **WHEN** no available emulator plays the console of a game
- **THEN** the game stays in the library, and Play offers to open the page of the emulators

### Requirement: Start without a shell
The app SHALL start the emulator directly, with the full path of the game file as one argument, whatever characters it
has. Right before the start it SHALL check that the program and the file exist. A Flatpak SHALL get read access to the
folder of the game for that start only.

#### Scenario: Special characters
- **WHEN** the file is `Tom & Jerry "50%" $HOME.iso`
- **THEN** the emulator gets exactly this path, and nothing else is run

#### Scenario: Flatpak without access
- **WHEN** a Flatpak emulator has no permission for the disk of the games
- **THEN** the game starts, and the permanent permissions of the Flatpak do not change

#### Scenario: File is gone
- **WHEN** the game file was deleted after the last scan
- **THEN** no emulator starts, and the app says that the file is missing

### Requirement: Remove a game or a folder
Removing a game or a game folder SHALL remove only what GameNode knows, never a file. The sessions SHALL stay in the
database. A removed game SHALL NOT come back with the next scan, and the user SHALL be able to bring removed games back.

#### Scenario: Remove a folder
- **WHEN** the user stops using a game folder and confirms
- **THEN** its games leave the library, and the files on the disk stay

#### Scenario: Add the folder again
- **WHEN** the user adds the same folder later
- **THEN** its games come back with their former match and play time

### Requirement: Only features that work are offered
For an emulated game the app SHALL NOT offer game tools, Install or Uninstall. It SHALL offer achievements only for a game
that RetroAchievements knows, and save protection only on Windows for an emulator whose places for saves are known.

#### Scenario: Menu of a game
- **WHEN** the user opens the menu of an emulated game
- **THEN** it has no action for game tools or for a store

#### Scenario: Console without RetroAchievements
- **WHEN** the user opens the details of a Switch game
- **THEN** they show no section for achievements and no message about it

### Requirement: Neutral texts
The texts about emulators, game files and system files SHALL say what the app does and what the user can do. The app
SHALL NOT show a warning, a notice or a question about their legal status or their origin.

#### Scenario: Add a console folder
- **WHEN** the user adds a folder for any console, or uses any emulator
- **THEN** no legal notice and no extra confirmation appears

### Requirement: Arcade games
The app SHALL accept game folders for the console Arcade. The title of an arcade game SHALL come from the RetroAchievements
table, because its file name is a code. An arcade game that the table does not know SHALL keep the file name as its title
until the user changes it.

#### Scenario: Known code
- **WHEN** the file is `mslug.zip` and the table knows it
- **THEN** the title is `Metal Slug`

#### Scenario: Unknown code
- **WHEN** the table does not know the file
- **THEN** the entry is playable with its file name as the title, and no title search is made for it

### Requirement: Take over from RetroArch
The user SHALL be able to import the playlists of a RetroArch that the app found. The app SHALL propose the folders of their
games with the console of the playlist, and SHALL take the names and the chosen cores. The user SHALL confirm the list. The
app SHALL NOT change a file of RetroArch.

#### Scenario: Playlist of one console
- **WHEN** the playlist `Nintendo - Super Nintendo Entertainment System.lpl` has 40 games in one folder
- **THEN** that folder is proposed for Super Nintendo, and after the confirmation the games have the names of the playlist

#### Scenario: Playlist that is no console
- **WHEN** a playlist has a name that no console has, or its files are gone
- **THEN** it is shown as not imported with the reason, and the others go on

### Requirement: Take over from ES-DE and EmuDeck
When the settings of ES-DE or EmuDeck name a folder for games on this computer, the app SHALL offer it as a folder with
consoles. It SHALL add nothing without a confirmation, and SHALL NOT change the settings of these programs.

#### Scenario: EmuDeck
- **WHEN** EmuDeck keeps its games in `D:\Emulation\roms` and the user opens the page of the emulators
- **THEN** the app offers this folder with the consoles whose subfolders have games

#### Scenario: Offer closed
- **WHEN** the user closes the offer
- **THEN** it does not come back by itself, and the folder can still be added by hand
