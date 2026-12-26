# Spec Delta

## ADDED Requirements

### Requirement: Emulated games are known by their start
An emulated game SHALL be running while the emulator that GameNode started for it runs, or a program that the emulator
started. This SHALL come before the folder rules and the process rules of other entries. A game folder SHALL NOT make a
game running.

#### Scenario: Play from GameNode
- **WHEN** the user starts an emulated game from GameNode and closes the emulator after an hour
- **THEN** that game has one session of an hour, and the recap and the diary show it

#### Scenario: Emulator is also a library entry
- **WHEN** the emulator lies in the folder of a Steam or DRM-free entry, and GameNode starts an emulated game with it
- **THEN** the time counts for the emulated game and not for the emulator

#### Scenario: Two games
- **WHEN** GameNode starts two emulated games with the same emulator, one after the other, and both processes run
- **THEN** each process counts for its own game

#### Scenario: Emulator that starts itself again
- **WHEN** the first process ends within ten seconds after it started another one
- **THEN** the session goes on with the other process

### Requirement: Emulated games opened outside GameNode
When a process of a known emulator names the file of an emulated game in its arguments, that game SHALL be running, on
Windows and Linux. The app SHALL read arguments only of programs that fit an emulator of the user, and SHALL NOT log, save
or send them. When it cannot tell the game, it SHALL record no session and SHALL NOT guess.

#### Scenario: Desktop shortcut or another launcher
- **WHEN** another launcher starts PCSX2 with the file of a game in the library
- **THEN** that game is shown as running, and its session is recorded

#### Scenario: GameNode restarts
- **WHEN** GameNode restarts while an emulated game runs that it started before
- **THEN** the old session ends at its last checkpoint, and a new one starts for the same game

#### Scenario: Game chosen inside the emulator
- **WHEN** the user opens DuckStation without a game and chooses one in it
- **THEN** no game is shown as running and no session is recorded

#### Scenario: Arguments cannot be read
- **WHEN** the system does not give the arguments of a process
- **THEN** games that GameNode started are still counted, and nothing else changes

### Requirement: Time that an emulator wrote down
When an emulator that keeps the played time of each game ran without a known game, the app SHALL read that record after the
emulator closed. The added time SHALL become a session of the game, not longer than the emulator ran and ended at its
exit. Such a session SHALL show no recap.

#### Scenario: Game chosen inside RetroArch
- **WHEN** the user opens RetroArch, plays a library game for 30 minutes from its menu and closes it
- **THEN** the diary of that game gets a session of 30 minutes

#### Scenario: Two games in one run
- **WHEN** the record of two games grew by 20 and 10 minutes
- **THEN** each game gets its own session, one after the other, and no time counts twice

#### Scenario: Not clear
- **WHEN** the record fits two games of the library, or was turned off in the emulator
- **THEN** no session is recorded

### Requirement: Another game in the same run
When GameNode knows the game with which an emulator started, the time until the emulator closes SHALL count for that game.
The details of an emulated game SHALL say how its time is counted.

#### Scenario: Change of the game
- **WHEN** GameNode started a game and the user opens another one inside the same emulator
- **THEN** the whole time counts for the first game, and the user can correct the session in the diary
