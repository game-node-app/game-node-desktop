# desktop-local-state

## ADDED Requirements

### Requirement: Persist the setup of RTSS
The local database SHALL keep the values that RTSS had before the setup, the FPS limits that the application set, with the former limits, global and of each program, and the program name of each game that ran. They SHALL belong to this computer, not to the account.

#### Scenario: Removal after a restart
- **WHEN** the user sets up RTSS, restarts the application and later removes the setup
- **THEN** the values from before the setup return

#### Scenario: Former values not saved
- **WHEN** the former values cannot be read or saved
- **THEN** the application does not start the setup

#### Scenario: Sign-out
- **WHEN** the user signs out or signs in with another account
- **THEN** the setup and the limits do not change
