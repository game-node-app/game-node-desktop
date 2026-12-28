# Spec Delta

## ADDED Requirements

### Requirement: Keep the names of played games
The database SHALL keep, for each account, the last known title of each entry that has a session. It SHALL keep the title when the entry leaves the library. A new title of the entry SHALL replace the old one.

#### Scenario: Game leaves the library
- **WHEN** the user removes a DRM-free game that has sessions and restarts the app
- **THEN** its sessions and its title are still there

#### Scenario: Title changes
- **WHEN** a store gives another title for a played game
- **THEN** the new title is kept

#### Scenario: Data of an older version
- **WHEN** an older database has sessions of games that are in the library, and of one that is not
- **THEN** the first ones get the title of their entry, and the last one gets the title of its GameNode game when that is stored

#### Scenario: No title is known
- **WHEN** neither the library nor the stored games know a title for old sessions
- **THEN** the sessions stay, and the game is shown as Removed game

#### Scenario: Guest signs in
- **WHEN** the guest and the account both have a title for one entry
- **THEN** the title of the account stays, and the other titles of the guest go to the account
