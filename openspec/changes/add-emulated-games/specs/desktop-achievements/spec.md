# Spec Delta

## MODIFIED Requirements

### Requirement: Icon hosts come from the manifest

Achievement icons SHALL be fetched only over HTTPS from the hosts that the manifest of the store
names in `icon_hosts`, and for emulated games from the image host of RetroAchievements. The library and the screens SHALL keep no host list of their own. An icon that
cannot be fetched SHALL show a placeholder and SHALL NOT hide the achievement.

#### Scenario: Steam icon from a declared host
- **WHEN** a Steam achievement icon uses HTTPS on a host in the Steam manifest
- **THEN** the icon is downloaded once, cached, and shown from the cache

#### Scenario: Host of another store
- **WHEN** an icon points to a host that only another store's manifest declares
- **THEN** it is not fetched and a placeholder is shown

#### Scenario: Redirect to an undeclared host
- **WHEN** a declared host redirects to a host that the manifest does not declare
- **THEN** the redirect is not followed and a placeholder is shown

#### Scenario: Icon of RetroAchievements
- **WHEN** the achievement of an emulated game has an icon on another host than the one of RetroAchievements
- **THEN** it is not fetched and a placeholder is shown

### Requirement: Achievement messages name the provider

Achievement messages SHALL name the entry's provider by its declared display name, or RetroAchievements
for an emulated game, and SHALL NOT name another store. This covers the privacy, not-connected and sign-in-again messages of the detail
pane and of the full list. The surrounding text SHALL be translated.

#### Scenario: Steam privacy failure
- **WHEN** Steam does not disclose an account's achievements
- **THEN** the detail pane and the full list explain that Steam's privacy settings prevent reading
  them

#### Scenario: Provider not connected
- **WHEN** a store with achievements is not connected and a game has none stored
- **THEN** the detail pane says that connecting that store, by its display name, shows achievements

#### Scenario: Translated message
- **WHEN** the language is Brazilian Portuguese and the Steam session needs a new sign-in
- **THEN** the message is in Portuguese and names `Steam`

#### Scenario: Emulated game
- **WHEN** the achievements of an emulated game cannot be read
- **THEN** the message names RetroAchievements, and not the emulator or "Emulated"

### Requirement: The manifest declares achievements

A store's manifest SHALL declare the `achievements.read` permission for its games to have
achievements. A store without it SHALL offer none, and its games SHALL show no achievements section. An emulated game
SHALL have achievements when RetroAchievements knows it, without a manifest.

#### Scenario: Steam declares achievements
- **WHEN** the Steam manifest has `achievements.read`
- **THEN** Steam entries can have their achievements read

#### Scenario: Provider without achievements
- **WHEN** an entry belongs to a store without that permission, as a DRM-free game
- **THEN** no read is attempted and its detail pane shows no achievements section

#### Scenario: Recognised emulated game
- **WHEN** an emulated game has a RetroAchievements id
- **THEN** its detail pane shows the achievements section

### Requirement: Refresh is automatic and never blocks

Reads SHALL run outside the interface thread, one batch at a time for each store. They SHALL be asked
for when a stale game is selected, shortly after a tracked game exits, by a paced import of the
library, and by reconciliation. Emulated games SHALL have no import and no reconciliation.

#### Scenario: Selecting a stale game
- **WHEN** the user selects a game whose data is older than an hour, or whose language changed
- **THEN** the stored data is shown at once and that game is asked for first

#### Scenario: Game exits
- **WHEN** a tracked game stops running
- **THEN** that game is asked for once, a short moment later

#### Scenario: Large library
- **WHEN** a library holds thousands of games
- **THEN** background reads are paced by the number of games, the window stays responsive, and a new
  import resumes without asking again for the games that are fresh

#### Scenario: Rate limited
- **WHEN** the store reports rate limiting
- **THEN** background reads pause, the pause grows up to an hour, and the stored data stays visible

#### Scenario: Reconciliation
- **WHEN** reconciliation runs
- **THEN** it asks for a game whose list is older than seven days, whose last attempt to find none is
  older than thirty days, or whose failure is old enough to try again

#### Scenario: Reconciliation of emulated games
- **WHEN** reconciliation runs and the library has recognised emulated games
- **THEN** none of them is asked for
