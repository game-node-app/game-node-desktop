# Spec Delta

## MODIFIED Requirements

### Requirement: Steam library scanning
The Steam scanner SHALL read every library folder that `libraryfolders.vdf` lists and each
`appmanifest_*.acf` in it. A game SHALL be included when its app manifest has a numeric app id and
its install folder exists. Steam runtimes, Proton builds and redistributables SHALL NOT appear, from
the manifest's excluded ids and from the app type in Steam's own app info.

On Windows, an item that Steam's app info calls an `application` SHALL stay in the library and SHALL NOT count as
a running game. An item without a known type SHALL count as a game.

#### Scenario: Games across several library folders
- **WHEN** Steam has games in its main folder and on a second drive
- **THEN** games from every listed folder appear with their install folders

#### Scenario: Unreadable or malformed file
- **WHEN** a library folder is offline or one app manifest is malformed
- **THEN** that folder or game is skipped and logged, and the other games still appear

#### Scenario: Steam tools are hidden
- **WHEN** Steam Linux Runtime, Proton or Steamworks Common Redistributables are installed
- **THEN** they are not shown as games

#### Scenario: A program that runs all day
- **WHEN** Wallpaper Engine, which Steam calls an application, runs on Windows
- **THEN** it is in the library, it is not marked as running, and no play session starts
