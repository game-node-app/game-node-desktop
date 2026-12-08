# Spec Delta

## ADDED Requirements

### Requirement: Steam tool apps never become games

On Linux the Steam scan SHALL exclude an installed app whose appinfo `common.type` is `tool`,
`config` or `dlc` even when its id is absent from the manifest's `exclude_ids`, and SHALL keep
`exclude_ids` authoritative for catalog records and non-Linux scans. A missing or unsupported
appinfo SHALL fall back to `exclude_ids`; an app of type `game` SHALL never be hidden by the type
rule.

#### Scenario: A new Steam Linux Runtime is installed
- **WHEN** Steam installs Steam Linux Runtime 4.0 (`4183110`) and Proton 11.0 (`4628710`)
- **THEN** neither appears as a library entry, from the installed scan or from the owned catalog

#### Scenario: Appinfo identifies a tool
- **WHEN** an installed app's appinfo `common.type` is `tool`, `config` or `dlc` and its id is not listed
- **THEN** the scan leaves it out while the other installed games still appear

#### Scenario: A game keeps its game type
- **WHEN** an installed app's appinfo `common.type` is `game`
- **THEN** the type rule keeps it and the rest of the scan business is unchanged

#### Scenario: Appinfo is unavailable
- **WHEN** the appinfo cache is missing, unreadable or an unsupported version
- **THEN** only the manifest's `exclude_ids` apply and an unknown app is not hidden by a guessed type
