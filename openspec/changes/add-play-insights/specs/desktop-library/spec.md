# Spec Delta

## MODIFIED Requirements

### Requirement: Sidebar scopes and store shortcuts
The sidebar SHALL offer Home, Insights, the scopes All games, Installed, Favorites, Recently played (the last 14 days), Running and Free up space, each with its count, and one item per store that sets the Store filter to that store alone. A store item SHALL be highlighted only when the Store filter holds exactly that store. The header title SHALL name the active scope, store, collection or saved view.

#### Scenario: Recently played
- **WHEN** the user selects Recently played
- **THEN** only entries last played in the last 14 days are shown in the current sort, and the header says Recently played

#### Scenario: Free up space
- **WHEN** the user selects Free up space
- **THEN** only installed games that do not run and were not played for 90 days, or never, are shown, the largest first
- **AND** the former sort comes back when the user leaves the scope

#### Scenario: Store shortcut
- **WHEN** the user selects Epic under Stores
- **THEN** the scope becomes All games, the Store filter is Epic, a Store: Epic chip appears and Epic is highlighted

#### Scenario: Store counts ignore the store facet
- **WHEN** Store: Steam is active
- **THEN** the Epic sidebar count still shows how many Epic entries the other facets leave
