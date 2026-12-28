# Spec Delta

## ADDED Requirements

### Requirement: The app is not one of its games
The plugin of the Linux package manager SHALL leave out the package `gamenode-desktop`, as it does for the packages of Steam,
Heroic and Lutris.

#### Scenario: Installed from a package
- **WHEN** the app was installed from its .deb or .rpm and scans the Linux packages
- **THEN** GameNode Desktop is not in the library and does not count as a running game
