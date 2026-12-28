# Spec Delta

## MODIFIED Requirements

### Requirement: What the summary counts
The summary SHALL show the play time, the days played, the number of games, the new games, a bar for each
day or month, the six most played games and the longest session. It SHALL count only sessions that this
computer saw, also those of games that left the library, and SHALL leave out hidden games and sessions under one minute. The page SHALL say where its
numbers come from.

#### Scenario: Other computers
- **WHEN** another computer of the account measured play time in the month
- **THEN** that time is not in the summary

#### Scenario: Hidden game
- **WHEN** the user hides a game while the page is open
- **THEN** its time, achievements and place in the list go away

#### Scenario: Open a diary
- **WHEN** the user chooses a game of the list
- **THEN** its diary opens, and going back returns to the summary

#### Scenario: Game left the library
- **WHEN** a game with 20 hours in the year is no longer in the library
- **THEN** its hours count and its title is in the list, with a placeholder when there is no cover, and it opens no diary
