# Spec Delta

## MODIFIED Requirements

### Requirement: What matching sends
For a signed-in user, matching SHALL send the store ids of the visible store games and the RetroAchievements ids of the emulated games. For a guest it SHALL send no store id, but the titles of the installed store games without a match. For both, it SHALL send the title of each DRM-free game, of each emulated game, of each game found in a watched folder, and of an unmatched game that the user selects or matches by hand. It SHALL NOT send paths.

#### Scenario: Signed-in user
- **WHEN** a signed-in user has store games whose ids can be looked up
- **THEN** their ids are sent, and their titles only when such a game has no match and the user selects it or opens Match

#### Scenario: Guest
- **WHEN** a guest has twenty installed store games without a match
- **THEN** the titles of the games that have an id to look up are sent one after the other, without the ids

#### Scenario: Game found in a watched folder
- **WHEN** a watched folder has a program with strong evidence for the title of exactly one game in the save list
- **THEN** the application adds the game and sends its title, with or without an account, before the user reviews it
- **AND** nothing is sent about the other folders and programs

#### Scenario: DRM-free game of a signed-in user
- **WHEN** the save list knows store ids for a DRM-free game
- **THEN** its title and these ids are sent; for a guest only the title is sent

#### Scenario: Emulated game
- **WHEN** a new emulated game is looked up
- **THEN** only its RetroAchievements id or its title is sent, not its hash, its file name, its path or the name of the
  emulator

## ADDED Requirements

### Requirement: Match emulated games by RetroAchievements id
For a signed-in user, an emulated game with a RetroAchievements id SHALL be looked up by this id first, as the id of a store.
Without an answer for the id, the match by title and console SHALL follow. An id that is found later SHALL NOT replace a
choice of the user.

#### Scenario: Translated file name
- **WHEN** a file has a name that no game in the catalog has, and its RetroAchievements id leads to one game
- **THEN** that game is matched

#### Scenario: Id without a game
- **WHEN** GameNode does not know the id yet
- **THEN** the game is looked up by title and console, and the id is asked for again later

### Requirement: Match emulated games by title and console
The app SHALL match an emulated game by itself only when exactly one game on the console of the file has the same title.
The comparison SHALL ignore case, accents and signs, because a file name cannot have every sign; when several games
differ only in signs, the one whose signs a file name would show SHALL win. The search SHALL be known to have every game
with this title: it was complete, or its answer goes on with other titles. Every other result SHALL stay a suggestion.

#### Scenario: Same title on two consoles
- **WHEN** the catalog has two games with the title of the file, and only one of them is on its console
- **THEN** that game is matched

#### Scenario: Original and remake
- **WHEN** two games with the same title are on the console of the file
- **THEN** the game is not matched by itself, and both are suggested

#### Scenario: Sign that a file name cannot have
- **WHEN** the file is `The Legend of Zelda - A Link to the Past.sfc` and the catalog has `The Legend of Zelda: A Link to the Past`
- **THEN** that game is matched

#### Scenario: Long answer
- **WHEN** the catalog has more results than one answer holds, and the answer ends with other titles
- **THEN** the game with the same title on the console is matched
- **AND** nothing is matched when the answer ends with the same title, because more of them can follow

#### Scenario: Match by hand
- **WHEN** the user opens Match for an emulated game
- **THEN** the filter shows its console, and the user can show all results

### Requirement: Many new games are looked up slowly
The app SHALL look up new emulated games one after the other in the background, and SHALL continue after a restart where
it stopped. Without a connection, or when the server asks to wait, it SHALL pause and go on later. A game SHALL be
playable before its answer.

#### Scenario: Five hundred games
- **WHEN** a new folder has 500 games
- **THEN** all are in the library after the scan, and the covers arrive while the matches come in

#### Scenario: Restart in the middle
- **WHEN** the app closes after 200 answers
- **THEN** the next start asks only for the other 300
