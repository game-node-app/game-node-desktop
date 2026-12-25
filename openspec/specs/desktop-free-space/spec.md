# desktop-free-space Specification

## Purpose

Help the user to find installed games that take much room and that nobody plays, and lead to the place where the store
uninstalls them. The app itself deletes no game.

## Requirements

### Requirement: The list to free up space
The sidebar SHALL offer Free up space, with a count. The list SHALL hold the installed games that do not run and that were
not played in the last 90 days, as far as the app knows. A game that was never played SHALL be in it. A game with play time
and no date SHALL NOT be in it.

#### Scenario: Old and new play
- **WHEN** one installed game was played 91 days ago and another one 89 days ago
- **THEN** only the first one is in the list

#### Scenario: Play time without a date
- **WHEN** a store tells hours for a game and not when it was played last
- **THEN** the game is not suggested

#### Scenario: Nothing to suggest
- **WHEN** all installed games were played lately
- **THEN** the page says that there is no game to suggest

### Requirement: The largest games first
The list SHALL open with the largest games first. The user SHALL be able to choose another order in it. When the user leaves
the list without choosing one, the library SHALL get back the order from before.

#### Scenario: Order comes back
- **WHEN** the library is ordered by play time, and the user opens Free up space and goes back to all games
- **THEN** the list was ordered by size, and the library is ordered by play time again

#### Scenario: Chosen order
- **WHEN** the user chooses another order in the list and goes to all games
- **THEN** the chosen order stays

### Requirement: Sizes and their sum
The page SHALL show the size of each game, the sum of the list and the sum of the selection. A size that is not known SHALL
show as unknown, and the sum SHALL tell how many games have no known size.

#### Scenario: One unknown size
- **WHEN** the list has two games and the size of one is not known
- **THEN** the sum has the known size and says that one game has no known size

### Requirement: Where a size comes from
The size of a store game SHALL come from the plugin of its store. For a DRM-free game, on Windows, the app SHALL add up the
files of its folder in the background, one game at a time and not while a game runs. It SHALL NOT follow links out of the
folder, and SHALL measure again after a week.

#### Scenario: Game starts
- **WHEN** a game starts while a folder is measured
- **THEN** the measurement stops and is tried again after the game

#### Scenario: Folder cannot be read
- **WHEN** a part of the folder cannot be read
- **THEN** the size is unknown, and no wrong size shows

### Requirement: Uninstall in the store
For an installed game whose store names an address to uninstall, the menus of the game SHALL offer to uninstall it in the
store. The app SHALL open that address and SHALL delete nothing itself. The game SHALL stay installed in the library until a
scan of the store tells otherwise. For a store without such an address, the menus SHALL NOT have this item.

#### Scenario: Store can uninstall
- **WHEN** the user chooses Uninstall in the store
- **THEN** the store opens with its own question, and the library does not change yet

#### Scenario: Running game
- **WHEN** the game runs
- **THEN** the item is off and says why

#### Scenario: Store without an address
- **WHEN** the manifest of the store names no address to uninstall
- **THEN** the menu has no item to uninstall
