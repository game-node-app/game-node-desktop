# desktop-local-state

## ADDED Requirements

### Requirement: Persist overlay profiles
The local database SHALL keep the default profile, the mode and the custom profile of each game, whether the default follows the user's file, and whether the change was last seen in the store. They SHALL belong to this computer, not to the account.

#### Scenario: Restart
- **WHEN** the user sets a custom profile, closes the application and opens it again
- **THEN** the mode and every value of the profile are the same

#### Scenario: Sign-out
- **WHEN** the user signs out of GameNode or signs in with another account
- **THEN** the profiles and the modes do not change

#### Scenario: A lost overlay file
- **WHEN** the file that a game reads for its overlay is missing at the start of the application
- **THEN** the application writes it again from the database

#### Scenario: Failed read
- **WHEN** the profiles could not be read
- **THEN** the application writes and deletes no overlay file
