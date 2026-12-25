# Spec Delta

## ADDED Requirements

### Requirement: A taken-over store game stays taken over
A DRM-free game that took over the tracking of a store entry SHALL keep that link when its program is located again, when it comes back after a removal, and when another of its programs is chosen. While the link exists and the store has a play time counter, the time that the application measured for the game SHALL NOT be sent to GameNode.

#### Scenario: Locate the program again
- **WHEN** a DRM-free game that took over a store game with a counter is located at a new path and then played
- **THEN** GameNode gets the total of the store only, and the store entry records no session of its own

#### Scenario: Removed and found again
- **WHEN** such a game is removed and a later check or selection brings it back with its identity
- **THEN** it still has the link and its custom cover

### Requirement: A missing link to a store game is repaired
After a scan, an active DRM-free game without a link whose program lies in the folder of an installed store game SHALL be linked to that store entry, without changing its match or its settings. Measured time that GameNode already has for it and that the counter of the store covers SHALL be taken back. A game outside the folders of the store games SHALL NOT change.

#### Scenario: Registration damaged by an earlier version
- **WHEN** a scan ends and a DRM-free game without a link has its program in the folder of a store game with a counter
- **THEN** the game is linked, and the next synchronization sets its measured time at GameNode to zero

#### Scenario: Separate copy
- **WHEN** a DRM-free game matches the same catalog game as a store entry but lies in another folder
- **THEN** no link is made and its measured time is still sent

### Requirement: Failed catalog questions are asked again
When the catalog could not be asked about a DRM-free game or a found game, the application SHALL ask again while it runs, no sooner than five minutes after a failure. A question that waited for a verified session SHALL be asked when the session is verified. A failure SHALL NOT be kept or shown as an answer that no game fits.

#### Scenario: The network comes back
- **WHEN** a game is added while GameNode cannot be reached and GameNode can be reached again later
- **THEN** the game gets its match without a restart of the application

#### Scenario: Suggestion for a found game
- **WHEN** the search for a found game fails and works five minutes later
- **THEN** its row shows the suggestion

#### Scenario: Answer without a game
- **WHEN** the catalog answers and no game fits
- **THEN** the question is not repeated for the same version of the registration

### Requirement: The game editor waits for the answer to Save
After Save, the game editor SHALL stay open until the change is saved or refused. It SHALL close when the change is saved. When the change is refused, also because another change is running, it SHALL keep the typed values and show the reason. A change of the game from elsewhere SHALL replace only the fields whose saved value changed.

#### Scenario: Wrong folder
- **WHEN** the user edits the title and the folder and saves, and the folder does not exist
- **THEN** the editor stays open with both typed values and says that the folder is not valid

#### Scenario: Another change is running
- **WHEN** the user saves while the application still works on another DRM-free game
- **THEN** the editor stays open and says to try again

#### Scenario: Saved
- **WHEN** the change is saved
- **THEN** the editor closes

#### Scenario: Program located while editing
- **WHEN** the user typed a new title, did not save it, and locates the program
- **THEN** the paths show the new program and the typed title stays
