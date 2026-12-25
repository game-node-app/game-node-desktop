# Spec Delta

## ADDED Requirements

### Requirement: The counts of the full list have one source

The total, unlocked and locked counts of the full list SHALL come from the rows of the list. While the rows are
not available, all three SHALL come from the stored summary of the game. Locked SHALL never be less than
zero, and a difference between the list and the summary SHALL NOT end the application.

#### Scenario: Saved list is missing
- **WHEN** the summary says 5 of 20 unlocked and the database gives no rows for the game
- **THEN** the application keeps running, and the window shows 5 of 20 unlocked and Locked 15

#### Scenario: Saved list is older than the summary
- **WHEN** the summary says 55 of 58 unlocked, and the saved list has 50 rows with 30 unlocked, because the last
  write failed
- **THEN** the window shows 30 of 50 unlocked, Locked 20, and the 50 rows

### Requirement: The full list says why it has no rows

The full list SHALL tell apart a list that loads, a saved list that could not be read, a game without
achievements, and a filter that lets nothing through. A saved list without rows SHALL count as unreadable
when the summary has a total above zero. One opening SHALL NOT repeat a read that failed.

#### Scenario: List is loading
- **WHEN** the window opens and the saved list has not arrived
- **THEN** it says that the achievements load

#### Scenario: List cannot be read
- **WHEN** the database cannot be read, or holds no rows for a game whose summary has achievements
- **THEN** the window says that the saved achievements could not be read, and does not say that the game has none

#### Scenario: Game without achievements
- **WHEN** the store answered with no achievements for the game
- **THEN** the window says that the game has no achievements, whatever filter is chosen

#### Scenario: Store answers later
- **WHEN** the window says that the list could not be read and a complete answer of the store arrives
- **THEN** the window shows the achievements of that answer

#### Scenario: Open again
- **WHEN** the user closes the window after a failed read and opens it again
- **THEN** the saved list is read once more

### Requirement: The diary keeps its unlocks after a failed read

When the saved achievements of a game cannot be read while its diary is open, the diary SHALL keep the
unlocks that it already shows.

#### Scenario: Read fails while the diary is open
- **WHEN** the diary shows unlocks and a later read of them fails
- **THEN** the same unlocks stay on the screen
