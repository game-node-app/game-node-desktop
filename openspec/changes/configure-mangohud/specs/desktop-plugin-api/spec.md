# desktop-plugin-api

## MODIFIED Requirements

### Requirement: A store answers these questions

A provider SHALL answer `scan`, and MAY answer `session`, `owned`, `shared`, `counters`,
`achievements`, `sign_out`, `launch.get` and `launch.set`. `scan` SHALL be open to every plugin; the others SHALL need the
permission of their manifest. The application SHALL ask `launch.get` and `launch.set` only when a
plugin that comes with it declares `launch_changes`.

#### Scenario: Scan
- **WHEN** the application asks `scan` with the `fields` of the games found before, by id
- **THEN** the answer holds `records`, and may hold `root` and `folders` of the store and `keep` of games whose stored entries stay unchanged

#### Scenario: Partial scan
- **WHEN** a scan could read only a part of its sources and names the unread games in `keep`
- **THEN** the application leaves the stored entries of those ids unchanged and applies the records of the rest

#### Scenario: Session
- **WHEN** the application asks `session` with a credential
- **THEN** the answer names the account, a name, a token kept in memory and the credential to keep

#### Scenario: Owned and shared games
- **WHEN** the application asks `owned` or `shared` with a session
- **THEN** the answer holds the games with their id, name and named fields

#### Scenario: Counters
- **WHEN** the application asks `counters` with a session or with null
- **THEN** the answer holds the seconds and the last played time of each game

#### Scenario: Achievements of one game
- **WHEN** the application asks `achievements` with the session, the game id and the language
- **THEN** the answer says whether the game has achievements and lists them

#### Scenario: Read the start of a game
- **WHEN** the application asks `launch.get` with the id of a game
- **THEN** the answer holds the variables and the wrapper that the application put there, both empty when there are none, and says whether the game is a Windows program when the store knows it

#### Scenario: Change the start of a game
- **WHEN** the application asks `launch.set` with an id, variables and a wrapper
- **THEN** the store replaces only what the application put there before, and empty values remove it

#### Scenario: The start cannot change
- **WHEN** the store must be closed first, the user's own settings conflict, the store is in a Flatpak, or its file cannot be read
- **THEN** the plugin refuses with `client_running`, `conflict`, `sandboxed` or `unreadable` and changes nothing
