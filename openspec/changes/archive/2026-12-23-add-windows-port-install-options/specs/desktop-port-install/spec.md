# Spec Delta

## ADDED Requirements

### Requirement: Windows copy search follows Windows links and attributes

On Windows, a copy search SHALL NOT follow junctions, symbolic links or other reparse points, and SHALL skip hidden and system directories by attribute. A hidden folder the user adds as a root SHALL be walked; its hidden or system children SHALL NOT be. Each canonical directory SHALL be walked once.

#### Scenario: Junction loop

- **WHEN** a listed folder contains a junction pointing to one of its ancestors
- **THEN** the search does not follow it and terminates

#### Scenario: Hidden or system child

- **WHEN** a listed folder contains a hidden or system directory
- **THEN** the search does not read it or its children

#### Scenario: Hidden root

- **WHEN** the user adds a hidden folder explicitly
- **THEN** the folder is walked, and its hidden or system children are not

### Requirement: Windows copy search refuses system roots and compares Windows paths

The folder list SHALL refuse the drive root, `C:\Windows` and the GameNode data folder, and SHALL compare canonical `\\?\` paths case-insensitively. On Windows, guided setup SHALL search only in the folders the list holds and leaves enabled, on the player's request, with the same bounds and read-only rules as Linux.

#### Scenario: Refused roots

- **WHEN** a patch names the drive root, `C:\Windows` or the GameNode data folder
- **THEN** the entry is refused

#### Scenario: Case-insensitive duplicate

- **WHEN** the user adds `C:\Games` and `c:\games`
- **THEN** the duplicate is refused

#### Scenario: Happy path

- **WHEN** the user lists a folder and the wanted file is at its root or a few levels below
- **THEN** the search returns it, and the slot accepts it through the same candidate id as Linux

#### Scenario: Cancelled search

- **WHEN** the user cancels a search in progress
- **THEN** the search stops and the slot is left unchanged

### Requirement: Windows copy search suggests Downloads

On Windows the suggested folder SHALL be the user's Downloads folder from the Known Folder, and the search SHALL be on by default with the same editable list as Linux: defaults and player folders, enable, remove and add, in Settings and in the install dialog.

#### Scenario: First install before Settings

- **WHEN** the player opens a searchable slot before changing anything
- **THEN** guided setup offers *Search my folders* and searches the Downloads Known Folder

#### Scenario: Edit the list in the dialog

- **WHEN** the player opens the search and edits the folder list
- **THEN** the change is saved and the search re-runs in place, as on Linux
