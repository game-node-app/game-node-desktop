# Spec Delta

## ADDED Requirements

### Requirement: DRM-free games on Linux report how they run
On Linux a DRM-free entry SHALL report native execution or Proton with the name of its version, in the badge, the Execution facet and the Execution section. For a Windows program, the section SHALL offer Game settings to change the version. On Windows a DRM-free entry SHALL report nothing.

#### Scenario: Windows game
- **WHEN** a DRM-free game uses GE-Proton11-20
- **THEN** its badge reads `GE-Proton11-20` and the facet `Proton` includes it

#### Scenario: Automatic version
- **WHEN** no version was chosen for the game and there is no default
- **THEN** its badge reads `Proton`

#### Scenario: Change the version
- **WHEN** the user chooses the change action in the Execution section
- **THEN** Game settings opens at the Proton options, and no store is asked
