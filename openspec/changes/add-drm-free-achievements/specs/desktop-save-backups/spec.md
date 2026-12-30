# Spec Delta

## ADDED Requirements

### Requirement: Achievement files are part of the copies of a DRM-free game

A copy of the saves of a DRM-free game SHALL also hold the achievement files that the application knows for it. They SHALL
follow the same rules as its saves for the history, the restore, the preview and the user's cloud. A game without a save
profile SHALL get no copy only for its achievements.

#### Scenario: Copy after a session
- **WHEN** a DRM-free game with a save profile and an achievement file stops, and automatic backup is on
- **THEN** the new copy holds the saves and the achievement file

#### Scenario: Only the achievements changed
- **WHEN** the achievement file changed and the saves did not
- **THEN** a new version is made, as after a change of a save

#### Scenario: Restore
- **WHEN** the user restores a version with an achievement file
- **THEN** the preview lists that file with the saves, and it is restored with them

#### Scenario: Older version
- **WHEN** the user restores a version that was made before achievement files were part of the copies
- **THEN** the saves are restored and the present achievement file stays

#### Scenario: Another computer
- **WHEN** a version with an achievement file from Windows is restored from the cloud for the same game with Proton
- **THEN** the file goes to its place inside the prefix, also when this computer had no achievement file

#### Scenario: Another computer with an older application
- **WHEN** an older application that does not know achievement files finds such a version in the cloud
- **THEN** it leaves the version alone and says that an update is necessary

#### Scenario: Reading is stopped
- **WHEN** the user stopped the reading of local achievements
- **THEN** the files that were known before are still in the copies
