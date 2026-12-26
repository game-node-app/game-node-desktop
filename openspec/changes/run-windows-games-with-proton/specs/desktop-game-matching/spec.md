# Spec Delta

## MODIFIED Requirements

### Requirement: Infer a title before asking for a match
For DRM-free entries, the application SHALL attempt title inference from executable product metadata
when the platform exposes it, meaningful executable names and installation context, enriched by
manifest evidence when available. Generic engine, launcher and maintenance names SHALL not establish
an identity. It SHALL retain the detected title separately from the catalog title and allow the user
to edit it.

#### Scenario: Product metadata identifies the game
- **WHEN** `game.exe` has a meaningful product title supported by its installation context
- **THEN** that title is used for the first catalog lookup without asking the user to type it

#### Scenario: Useful executable name
- **WHEN** `Celeste.exe` has no useful product metadata
- **THEN** its meaningful filename is tried as title evidence and the entry remains playable during lookup

#### Scenario: Linux name and folder evidence
- **WHEN** a Linux manual game is added from `~/Age of Empires II/Empires2.exe` and no PE product metadata is available
- **THEN** the meaningful executable and folder names are tried as title evidence and the entry remains playable while matching is attempted

#### Scenario: Generic binary name
- **WHEN** a binary is named `Game-Win64-Shipping.exe` and its folder gives no reliable game identity
- **THEN** the name does not cause a speculative automatic match and manual search remains available
