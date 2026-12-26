# Spec Delta

## MODIFIED Requirements

### Requirement: The DRM-free provider is part of the application
The application SHALL have a provider of its own for DRM-free games, not a plugin: id `manual`, display name
DRM-free, playtime source `manual`. On Windows its scan SHALL read approved local registrations;
on other systems it SHALL list nothing. Its ids SHALL be installation identities rather than
catalog or save-manifest ids. Unapproved folder discoveries SHALL never be scanner records. It
SHALL not declare a store counter, an install action or an account.

#### Scenario: Scan manual registrations
- **WHEN** a scan runs after an executable was manually added
- **THEN** its `manual:<installation id>` entry appears alongside Steam entries without requiring another picker interaction

#### Scenario: GameNode identity changes
- **WHEN** the GameNode match or Ludusavi profile changes
- **THEN** the provider id, installation id and `manual` playtime source stay unchanged

#### Scenario: DRM-free outside Windows
- **WHEN** the application runs on Linux
- **THEN** the DRM-free provider lists no games and Settings shows its panel as unavailable

## ADDED Requirements

### Requirement: The emulated provider is part of the application
The application SHALL have a second provider of its own, on Windows and Linux: id `emulated`, shown as "Emulated" in the
language of the user. All emulators SHALL share it. It SHALL have no store account, store counter or install
action. No plugin SHALL be able to use its id.

#### Scenario: Several emulators
- **WHEN** the library has games for PCSX2 and for Dolphin
- **THEN** all of them are under one item "Emulated", and each one shows its console

#### Scenario: Id taken
- **WHEN** a plugin names `emulated` as its `provider_id`
- **THEN** the app refuses that plugin

#### Scenario: Nothing set up
- **WHEN** the user has no game folder
- **THEN** the sidebar has no item "Emulated", and no folder is read
