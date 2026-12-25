# Spec Delta

## MODIFIED Requirements

### Requirement: Never in the way of a game
While a game runs, the app SHALL show no message about an update over its pages, SHALL NOT look for one by
itself, and SHALL NOT start a download, an installation or the restart that ends one. A look that the user asks
for SHALL work, and its answer SHALL show in Settings. A download that ends during a game SHALL wait, and the user
SHALL start the installation after the game. When the user asks for a step that must wait, Settings SHALL name
the game that runs and SHALL say why it must end first. A copy that was not installed SHALL still open its download
page.

#### Scenario: Game starts during a download
- **WHEN** the user starts a game while the update is downloaded
- **THEN** the game goes on, and after it the app says that the version is ready to install

#### Scenario: Check during a game
- **WHEN** the user chooses Check for updates while a game runs
- **THEN** the app looks, and Settings shows the result

#### Scenario: Update during a game
- **WHEN** the user chooses to update while a game runs
- **THEN** nothing is downloaded, and Settings names the game and says that the update closes the app
