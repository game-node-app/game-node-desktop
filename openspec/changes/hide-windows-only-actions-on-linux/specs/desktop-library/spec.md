# Spec Delta

## MODIFIED Requirements

### Requirement: Empty library guidance
When a scan finds no game and no store is connected and no folder is watched, the library SHALL show
a first-run guide with its steps: sign in to GameNode, connect a store and, where DRM-free games are
supported, add a DRM-free folder. Each step SHALL show whether it is done and offer its action, and the
guide SHALL offer Rescan.

#### Scenario: A new installation
- **WHEN** the library is empty, no store account is connected and no folder is watched
- **THEN** the library shows the first-run guide, marks the sign-in step done for a signed-in user, and
  offers Connect and, on Windows, Choose folder

#### Scenario: Without an account
- **WHEN** a guest sees the guide
- **THEN** the sign-in step is open and offers Sign in, and the other steps work without it

#### Scenario: No game found but a store is connected
- **WHEN** a scan finishes with no game and a store account is already connected
- **THEN** the library says that no game was found, names the stores it looked in, and offers Rescan

#### Scenario: No installed games but other games
- **WHEN** the Installed filter is on and the library holds games that are not installed
- **THEN** the library explains that nothing is installed and offers to show all games

#### Scenario: A new installation on Linux
- **WHEN** the first-run guide is shown on Linux
- **THEN** it has two steps, and neither a step nor its introduction speaks of a DRM-free folder
