# Spec Delta

## MODIFIED Requirements

### Requirement: When nothing can be saved
The recap SHALL say why the status and the rating cannot be saved, for example without an account,
or for a game without a match. Offline, it SHALL save both on this computer for later when the library entry is
known. For a matched game outside the user's GameNode library, it SHALL
offer to add the game first.

#### Scenario: No account
- **WHEN** nobody is signed in and the recap opens
- **THEN** it shows the session and says that saving needs an account

#### Scenario: Offline
- **WHEN** the user saves a status and a rating for a known library game while GameNode cannot be reached
- **THEN** both show at once and go to GameNode later

#### Scenario: Game not in the library
- **WHEN** the game is matched and not in the user's GameNode library
- **THEN** the recap offers Add to GameNode in place of the status and the rating
