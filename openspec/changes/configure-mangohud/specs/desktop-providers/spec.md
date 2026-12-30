# desktop-providers

## ADDED Requirements

### Requirement: Launch options of Steam
On Linux the Steam plugin SHALL put the variables and the wrapper of the application directly before `%command%` in the launch options of one game, for the account that signed in last, and SHALL change nothing else in the file. Steam SHALL be closed.

#### Scenario: The user has launch options
- **WHEN** the launch options are `DXVK_ASYNC=1 %command% -novid` and the application adds its part
- **THEN** `DXVK_ASYNC=1` stays before that part and `%command% -novid` stays after it

#### Scenario: Only arguments
- **WHEN** the launch options are `-novid`, without `%command%`
- **THEN** the result is the part of the application, `%command%` and `-novid`

#### Scenario: Remove
- **WHEN** the application removes its part
- **THEN** the user's text stays, and the option is deleted when only `%command%` remains

#### Scenario: Steam is open
- **WHEN** Steam runs
- **THEN** the plugin refuses with `client_running` and the file is unchanged

#### Scenario: Another overlay
- **WHEN** the user's text has `mangohud`, a `MANGOHUD` variable or `gamescope`
- **THEN** the plugin refuses with `conflict` and the file is unchanged

#### Scenario: Failure while writing
- **WHEN** the new file does not read back with exactly the expected change
- **THEN** the file of Steam is as it was and the plugin answers with a failure

### Requirement: Start settings of a Heroic game
The Heroic plugin SHALL change the start of one game through that game's own MangoHud switch and environment variables, and SHALL keep every other value of its settings file.

#### Scenario: Game with the global variables
- **WHEN** the game has no variables of its own and Heroic has global ones
- **THEN** the game keeps the effect of the global ones and gets the one of the application

#### Scenario: MangoHud is already on
- **WHEN** MangoHud or gamescope is on for the game in Heroic and the application did not turn it on
- **THEN** the plugin refuses with `conflict`

#### Scenario: Heroic is open
- **WHEN** Heroic runs
- **THEN** the plugin refuses with `client_running`, because Heroic can write its former settings again

### Requirement: Start settings of a Lutris game
The Lutris plugin SHALL change the start of one game through the `system` settings of that game's file, and SHALL keep every other line of the file.

#### Scenario: Usual file
- **WHEN** the application adds its part to a file that Lutris wrote
- **THEN** only the MangoHud option and one environment variable below `system` are new

#### Scenario: A form that the plugin cannot edit safely
- **WHEN** the `system` settings use a form of YAML that the plugin does not know
- **THEN** the plugin refuses with `unreadable` and the file is unchanged

#### Scenario: MangoHud is already on
- **WHEN** MangoHud or gamescope is on for the game in Lutris and the application did not turn it on
- **THEN** the plugin refuses with `conflict`

#### Scenario: Lutris is open
- **WHEN** Lutris runs
- **THEN** the plugin refuses with `client_running`
