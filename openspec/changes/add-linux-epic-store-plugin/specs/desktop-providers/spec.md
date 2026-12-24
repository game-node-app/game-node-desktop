## MODIFIED Requirements

### Requirement: Bundled plugins and their systems

A store that comes with the application SHALL be an official plugin in the `plugins` folder beside
the program, and SHALL be loaded only where its manifest names a target. Steam SHALL name Windows
and Linux; Epic Games SHALL name Windows and Linux; the package manager plugin SHALL name Linux
only.

#### Scenario: Epic on Linux

- **WHEN** the application starts on Linux with the Epic package present
- **THEN** Epic Games is listed as a store with an account, installed games and play time

#### Scenario: Epic on Windows

- **WHEN** the application starts on Windows with the Epic package present
- **THEN** Epic Games keeps its registry/ProgramData discovery, account and play time unchanged

#### Scenario: Store for another platform

- **WHEN** a plugin's manifest names no target of the current system
- **THEN** that store is not loaded and not shown as a filter
