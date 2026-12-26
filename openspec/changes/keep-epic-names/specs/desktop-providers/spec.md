# Spec Delta

## ADDED Requirements

### Requirement: Epic names are kept between syncs
The Epic provider SHALL keep what Epic said of each catalog item, and SHALL ask in a sync only for items without a kept
answer that is still good. An answer SHALL be good for at least four and at most seven days, and answers that came together
SHALL NOT all expire at one moment. The provider SHALL keep only a name or a clear statement that the item is an add-on or a
program. It SHALL keep no token and no account id, and SHALL delete the names when it ends the session at a sign-out. At most four
questions for names SHALL run at the same time.

#### Scenario: Nothing changed
- **WHEN** the account syncs again and has the same games
- **THEN** the provider asks for the list of owned games and for no name that is still good, and gives the same games

#### Scenario: New game
- **WHEN** the account has one more game than in the last sync
- **THEN** the provider asks only for the name of that game

#### Scenario: Item missing in an answer
- **WHEN** Epic leaves an item out of its answer
- **THEN** the item is not in the catalog of this sync and is asked again in the next one

#### Scenario: Name changed at Epic
- **WHEN** Epic changes the name of a game
- **THEN** the first sync later than seven days after the last answer has the new name

#### Scenario: Failure in the middle
- **WHEN** a question for names fails after others were answered
- **THEN** the sync fails with the same error as before and gives no partial catalog, and the next sync asks only for the
  names that did not arrive

#### Scenario: Storage does not work
- **WHEN** the kept names cannot be read or saved
- **THEN** the provider asks Epic for the names and the catalog is complete
