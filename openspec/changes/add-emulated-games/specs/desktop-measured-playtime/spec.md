# Spec Delta

## MODIFIED Requirements

### Requirement: Only games without a counter
The app SHALL send measured totals for DRM-free games, for emulated games and for games of stores without a play time
counter, when they are matched. It SHALL NOT send measured time of a store with a counter, also when that store has no account here or
the user chose the internal play time source.

#### Scenario: DRM-free game
- **WHEN** the user plays a matched DRM-free game for an hour and the sync is on
- **THEN** its new total goes to GameNode after the session ends

#### Scenario: Store with a counter
- **WHEN** the user plays a game of a store that counts the time
- **THEN** the measured time of that game stays on this computer

#### Scenario: DRM-free game from a store folder
- **WHEN** a DRM-free game took the place of a library entry whose store counts the time
- **THEN** its measured time stays on this computer

### Requirement: What is sent
For each game the app SHALL send the GameNode game, the console of an emulated game or else the platform PC, the total of the ended sessions, the first start
and the last end, with a random id for the data folder and a key for the entry. It SHALL NOT send single sessions,
paths, names of programs or emulators, the name of the store or the name of the computer.

#### Scenario: Request
- **WHEN** a total is sent
- **THEN** the request tells neither the title nor the store nor the key of the library entry

#### Scenario: Emulated game
- **WHEN** the total of a Super Nintendo game is sent
- **THEN** it has the platform Super Nintendo, and not the name of the emulator

## ADDED Requirements

### Requirement: Emulated time counts once
GameNode SHALL count the larger value, not the sum, when both this app and RetroAchievements measured the same game on the
same console. This SHALL hold for every total, list and statistic that GameNode gives. The rule is part of the GameNode
server and is made there with this change.

#### Scenario: Both measured
- **WHEN** the app measured 12 hours and RetroAchievements 10 hours for the same game
- **THEN** the GameNode profile, the library and the recap count 12 hours

#### Scenario: RetroAchievements measured more
- **WHEN** the app measured 3 hours and RetroAchievements 10 hours for the same game
- **THEN** 10 hours count

#### Scenario: Two consoles
- **WHEN** the app measured the game on one console and RetroAchievements on another
- **THEN** both times count

#### Scenario: Without RetroAchievements
- **WHEN** the user has no RetroAchievements connection
- **THEN** the profile shows the time that the app measured
