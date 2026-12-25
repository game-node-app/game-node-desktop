## ADDED Requirements

### Requirement: A refused update leaves the plugin usable

When the package of an update cannot be downloaded, has another SHA-256 or is refused, the application SHALL report the
reason, keep the installed version and let the user try again without a restart. The refusal SHALL NOT change the state of
another plugin.

#### Scenario: The download fails

- **WHEN** the user updates a plugin and the package does not arrive
- **THEN** the page reports that the download failed, the installed version stays, and the user can start the update again

#### Scenario: Another plugin is being installed

- **WHEN** the update of one plugin is refused while another plugin is being installed
- **THEN** the other plugin stays busy until its own installation ends

### Requirement: A stopped extension gets no events

The application SHALL NOT start an extension for an event while the extension is stopped because it kept ending, did not
start, or has changed files. Such an event SHALL be dropped. Events SHALL arrive again after the user starts the extension.

#### Scenario: A game starts after repeated crashes

- **WHEN** a resident extension was stopped after three ends in ten minutes and a game starts
- **THEN** the program of the extension is not started

#### Scenario: The user starts the extension again

- **WHEN** the user starts the stopped extension and then a game starts
- **THEN** the extension gets the event

### Requirement: The order of versions

The application SHALL order versions by their three numbers and then by their pre-release part, as Semantic Versioning
does: numbers by value, a number before a text, fewer parts before more, and a pre-release before its release. The build part
SHALL NOT count.

#### Scenario: The tenth test version

- **WHEN** version `1.0.0-beta.9` is installed and the update list has `1.0.0-beta.10`
- **THEN** the update is offered

#### Scenario: The release after its test versions

- **WHEN** version `1.0.0-rc.2` is installed and the user imports `1.0.0`
- **THEN** the package is not refused as older
