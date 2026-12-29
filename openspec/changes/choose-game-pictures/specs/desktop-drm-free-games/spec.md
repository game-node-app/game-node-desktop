# Spec Delta

## MODIFIED Requirements

### Requirement: Custom cover for a DRM-free game
Game settings SHALL offer "Change pictures…", which opens the pictures of the game (`desktop-game-pictures`). A picture chosen there SHALL apply at once, whether or not Game settings are saved. An own cover that a DRM-free game had before this window existed SHALL stay, and SHALL take precedence over the GameNode cover.

#### Scenario: Change the cover
- **WHEN** the user opens the pictures from Game settings and picks a PNG for a DRM-free game
- **THEN** the library, detail pane and dialogs show that image for the game, also after the original file is deleted

#### Scenario: Matched game with a custom cover
- **WHEN** a DRM-free game with a custom cover is matched to a GameNode game
- **THEN** the custom cover is still shown

#### Scenario: Back to the GameNode cover
- **WHEN** the user chooses the default cover
- **THEN** the custom image is no longer shown and the GameNode cover, or the title placeholder, is shown

#### Scenario: Unreadable image
- **WHEN** the chosen file is not a readable image
- **THEN** an error is shown and the cover is unchanged

#### Scenario: Cancel keeps the old cover
- **WHEN** the user opens the file dialog for a picture and cancels it
- **THEN** the previous cover is still shown

#### Scenario: Cancel Game settings after a choice
- **WHEN** the user changes the title and the cover, and then cancels Game settings
- **THEN** the title is unchanged and the new cover stays

#### Scenario: Update from an earlier version
- **WHEN** a version without this window kept an own cover for a DRM-free game and the app is updated
- **THEN** the same cover is shown
