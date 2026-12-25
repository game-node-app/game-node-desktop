# Spec Delta

## ADDED Requirements

### Requirement: Linked store folders are read

A plugin that comes with the application and reads the folders of a store SHALL treat a symbolic link or
a junction to a folder as that folder. This holds for a place from its manifest, a library and a game
folder. A link that is broken or leads back to itself SHALL count as a missing folder and SHALL NOT stop
the rest of the scan.

#### Scenario: Steam only behind a link
- **WHEN** `~/.steam/steam` is a link to `~/.steam/debian-installation` and no other Steam place exists
- **THEN** the games of that Steam appear, Settings shows the real folder, and its play time is read

#### Scenario: Linked library or steamapps
- **WHEN** a Steam library folder or its `steamapps` folder is a link to a folder on another drive
- **THEN** the games in it appear

#### Scenario: Linked game folder
- **WHEN** an installed Steam or GOG game has a link or a junction in the place of its folder
- **THEN** the game appears as installed

#### Scenario: Linked compatibility tool
- **WHEN** a folder in Steam's `compatibilitytools.d` is a link to a tool, and a game uses that tool
- **THEN** the execution facts of the game have the tool's display name

#### Scenario: Linked configuration of another launcher
- **WHEN** `~/.config/heroic` or the `pga.db` of Lutris is a link
- **THEN** the games of that launcher appear

#### Scenario: Broken link or loop
- **WHEN** one library is a broken link, or a link that leads back to itself
- **THEN** that library gives no games, and the games of the other libraries appear

### Requirement: A Steam library reached by two paths counts once

The Steam scanner SHALL compare its roots and `steamapps` folders by their real paths. It SHALL read the
same folder once and count it once in the number of library folders.

#### Scenario: Link and real path listed
- **WHEN** `libraryfolders.vdf` lists a library by its real path and by a link to it
- **THEN** each game appears once and the scan reports one library folder

#### Scenario: Shared steamapps
- **WHEN** two libraries have a `steamapps` that is the same real folder
- **THEN** each game appears once and the scan reports one library folder

### Requirement: A running game is matched by its real folder

When the application finds the processes of a game by its install folder, the plugins of Steam, GOG and
Epic Games SHALL report the real path of an existing game folder, with every link followed. The
folder in a launch target MAY stay as the store wrote it.

#### Scenario: Game moved to another drive
- **WHEN** a Steam game folder on Windows is a junction to `E:\Games\Portal 2` and the game runs
- **THEN** its `install_dir` is `E:\Games\Portal 2` and the entry is marked as running

#### Scenario: Launch target of GOG
- **WHEN** the folder of a GOG game in the registry is a junction
- **THEN** the entry has the real folder, and its launch target keeps the folder from the registry
