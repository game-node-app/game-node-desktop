# Spec Delta

## MODIFIED Requirements

### Requirement: Persist manual installations and discovery decisions
Local storage SHALL retain stable manual installation ids, approved launch and tracking settings,
per-game runner settings and environment overrides, watched roots, candidates and ignore decisions
across restarts. Repair SHALL update an existing registration transactionally. GameNode chosen matches
SHALL remain account-specific; local registrations, runner settings, managed runtime records and
discovery decisions SHALL belong to the OS user and never contain credentials.

#### Scenario: Restart after add and ignore
- **WHEN** the user adds one game, ignores another candidate and restarts
- **THEN** the added entry returns with its settings and the ignored candidate is not suggested again

#### Scenario: Another GameNode account
- **WHEN** a different GameNode account signs in under the same OS user
- **THEN** it sees local installations, runner settings and OS-local save protection but does not inherit the previous account's catalog choices or playtime

#### Scenario: Runner settings survive restart
- **WHEN** the user chooses a runtime, sets `GAMEID`, adds arguments and sets environment overrides for a Linux manual game, then restarts
- **THEN** the next launch uses the same runtime, profile, arguments and overrides before any network request completes

## ADDED Requirements

### Requirement: Persist managed Windows runtimes

The local database SHALL keep each installed managed tool and Proton runtime with kind, version,
source, path, SHA-256 and default choice, and SHALL keep per-game environment overrides as rows of their
own. Lists SHALL NOT be stored as text in a column. A migration SHALL add this state without changing
existing games, matches, playtime or preferences.

#### Scenario: Round trip after restart
- **WHEN** UMU, Python and two Proton runtimes are installed, one selected as default, and the application restarts
- **THEN** the installed records, default and per-game choices are restored before a download is considered

#### Scenario: Older database upgrade
- **WHEN** an existing database without runner or runtime tables is opened
- **THEN** the migration adds the tables with safe defaults and keeps every existing registration and match

#### Scenario: Environment override rows
- **WHEN** a Linux manual game has two environment overrides and is saved and loaded again
- **THEN** both remain attached to that game in their saved order and no other game receives them

#### Scenario: Interrupted runtime install
- **WHEN** the application stops during a managed runtime download or extraction
- **THEN** no incomplete runtime is reported as installed and the partial private directory is removed on the next start
