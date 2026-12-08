# Spec Delta

## ADDED Requirements

### Requirement: Every play is recorded in a local history

Every validated play period SHALL be recorded in a local history for the signed-in account,
including a play by a provider that has a store counter, where no measured session is recorded.
A row SHALL carry the library key, the matched game when any, the provider's source, platform 6,
the start time and the last checkpoint. History SHALL NOT feed playtime totals, submissions or
measured sessions.

#### Scenario: Steam game with a store counter
- **WHEN** a counter-backed Steam game starts and Store is the selected source
- **THEN** one history row starts for that play, no measured session is recorded and no total changes

#### Scenario: Internal source
- **WHEN** a game starts while the Internal preference is selected
- **THEN** the play gets a history row and, when the provider is measurable, a measured session

#### Scenario: Unmatched game
- **WHEN** the played library entry has no GameNode match
- **THEN** the history row keeps the library key and no matched game

#### Scenario: Another account
- **WHEN** a different account signs in
- **THEN** the previous account's history rows are not returned

### Requirement: A play history row names how it ran

A row SHALL store the mode as `native`, `proton` or `unknown`; a normalized runtime when known
(`sniper`, `scout`, `steamrt4`); a normalized tool label when known (`Proton 11.0`,
`GE-Proton10-25`, `Proton-LayeredOverlay`); and the evidence as `live`, `configured` or `none`.
Live layer evidence SHALL win, the entry's stored execution facts SHALL be the fallback, and
neither SHALL yield `unknown` rather than a guess. Labels SHALL NOT contain paths, environment
values or command lines.

#### Scenario: Proton game
- **WHEN** a Steam game runs through a Proton tool inside Steam Linux Runtime 4.0
- **THEN** the row records `proton`, `steamrt4`, the Proton tool label and `live`

#### Scenario: Native game under Steam Linux Runtime
- **WHEN** a native game runs inside Steam Linux Runtime 3.0
- **THEN** the row records `native`, `sniper`, no Proton tool and `live`

#### Scenario: Configured fallback
- **WHEN** the process tree names no layer but the entry has stored execution facts
- **THEN** the row uses those facts and records `configured`

#### Scenario: No evidence
- **WHEN** neither the process tree nor the entry has execution facts
- **THEN** the row records `unknown` with `none`

### Requirement: Play history is bounded and never sent

History SHALL stay local: recording or reading a play SHALL make no request and SHALL NOT add a
sync payload field or remove rows during synchronization. Retention SHALL keep at most 500 rows per
account, deleting the oldest first, and SHALL never delete an open row. Reads SHALL filter by the
signed-in account.

#### Scenario: Sync is on
- **WHEN** plays are recorded and read while sync is enabled
- **THEN** no request is made and the sync payload is unchanged

#### Scenario: History is full
- **WHEN** an account records its 501st play
- **THEN** the oldest closed row is removed and the count stays at 500

#### Scenario: Open row
- **WHEN** retention runs while a play is running
- **THEN** that play's open row is kept
