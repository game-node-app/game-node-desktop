# Spec Delta

## MODIFIED Requirements

### Requirement: Icon hosts come from the manifest

Achievement icons SHALL be fetched only over HTTPS from the hosts that the manifest of the store
names in `icon_hosts`, for emulated games from the image host of RetroAchievements, and for a DRM-free game from the
hosts of the store that gave its list. The library and the screens SHALL keep no host list of their own. An icon that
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

#### Scenario: Icon of a DRM-free game
- **WHEN** the list of a DRM-free game came from a store and names an icon on a host of that store's manifest
- **THEN** the icon is downloaded once, cached, and shown from the cache

#### Scenario: Icon in the files of a DRM-free game
- **WHEN** the list of a DRM-free game names a picture that is a file inside the folder of the game
- **THEN** that picture is shown, and a path outside the folder shows a placeholder

### Requirement: The manifest declares achievements

A store's manifest SHALL declare the `achievements.read` permission for its games to have
achievements. A store without it SHALL offer none, and its games SHALL show no achievements section. An emulated game
SHALL have achievements when RetroAchievements knows it, and a DRM-free game when its files record them, both without a
store manifest.

#### Scenario: Steam declares achievements
- **WHEN** the Steam manifest has `achievements.read`
- **THEN** Steam entries can have their achievements read

#### Scenario: Provider without achievements
- **WHEN** an entry belongs to a store without that permission
- **THEN** no read is attempted and its detail pane shows no achievements section

#### Scenario: Recognised emulated game
- **WHEN** an emulated game has a RetroAchievements id
- **THEN** its detail pane shows the achievements section

#### Scenario: DRM-free game with recorded achievements
- **WHEN** achievement files were found for a DRM-free game
- **THEN** its detail pane shows the achievements section
