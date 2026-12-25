# Spec Delta

## MODIFIED Requirements

### Requirement: Show GameNode library membership
For a selected matched entry, the detail pane SHALL show whether the game is already in the user's GameNode library and, if so, its status and collections. The application SHALL show the cached account library state immediately and SHALL refresh that game's entry from GameNode when the entry is selected, so membership is never assumed from local data alone when GameNode can be reached.

#### Scenario: Game already in the GameNode library
- **WHEN** the user selects a matched game that is in their GameNode library as Finished
- **THEN** the detail pane shows Finished on GameNode with its collections and offers Edit on GameNode

#### Scenario: Membership cannot be read
- **WHEN** GameNode cannot be reached while the detail pane loads membership
- **THEN** the cached state, if any, stays visible, and Add to GameNode saves the addition on this computer until it can be sent

#### Scenario: Changed on the web
- **WHEN** the cache says Planned, the user changed the game to Playing on the web, and then selects it
- **THEN** the pane updates to Playing once the refresh answers, and the cache is updated

### Requirement: Add with a status and collections
Add to GameNode SHALL open a dialog where the user picks one status (Playing, Finished, Planned, Dropped or Ongoing) and any of their own GameNode collections. Confirming SHALL create the entry with platform PC through GameNode's existing collection-entry API. Cancelling SHALL send nothing.

#### Scenario: Add a game as Playing to a collection
- **WHEN** the user picks Playing and one of their collections and confirms
- **THEN** the game is in their GameNode library as Playing, on PC, in that collection
- **AND** the detail pane shows the new status

#### Scenario: Collection sets the status
- **WHEN** a selected collection has a default status
- **THEN** the dialog shows that status, as GameNode will apply it, before the user confirms

#### Scenario: Request fails
- **WHEN** GameNode refuses the create request
- **THEN** a localized error is shown, the dialog keeps the user's choices, and the user can retry

#### Scenario: Add offline
- **WHEN** the user confirms while GameNode cannot be reached
- **THEN** the game shows the chosen status, and the application says that the addition is saved on this computer and goes to GameNode later

### Requirement: Explicit editing of a detected game
The application SHALL offer Edit for a matched entry already in the GameNode library, filled with its
status and its collections. Confirming SHALL write those choices and keep the platforms and the
completion date as they were read. The GameNode library SHALL be read only to show the state of the
games that have a local entry and to mark catalogue results; a game that exists only at GameNode
SHALL NOT become an entry.

#### Scenario: Edit an existing detected game
- **WHEN** the user changes a detected game’s status and collections and confirms Edit
- **THEN** those choices are saved and the game remains editable
- **AND** its platforms and completion date are preserved according to the server’s status rules

#### Scenario: Edit save fails
- **WHEN** GameNode refuses an edit
- **THEN** the choices are retained for retry

#### Scenario: Edit offline
- **WHEN** the user confirms an edit while GameNode cannot be reached
- **THEN** the choices show at once and wait until they can be sent

#### Scenario: Existing collections cannot be loaded
- **WHEN** the dialog cannot load all existing collection choices
- **THEN** saving is disabled until the collections can be loaded

#### Scenario: Account-only games stay out of the library
- **WHEN** the account library contains a game that no local entry is matched to
- **THEN** it is not listed in the library, and it appears as In your library only in catalog search results

### Requirement: Add several games at once
With several matched entries selected, Add to GameNode SHALL apply one status and set of collections to every selected game that is not already in the user's GameNode library. The result SHALL be shown as a notification saying how many games were added, already present, saved for later, skipped or failed, with Undo and View on GameNode when at least one game was added.

#### Scenario: Mixed multi-selection
- **WHEN** the user adds five selected games, one of which is already in their GameNode library and one unmatched
- **THEN** the three other games are added, the existing entry is unchanged, the unmatched game is skipped, and the summary reports each outcome

### Requirement: Undo an add
After an add creates entries, its notification SHALL offer Undo while shown. Undo SHALL delete exactly the entries that add created, never entries that were already present, then refresh those games and report the result. An addition that still waits SHALL be undone without a request.

#### Scenario: Undo a multi-add
- **WHEN** an add creates three entries, skips one already present, and the user chooses Undo
- **THEN** the three created entries are deleted from the GameNode library, the existing one is untouched, and a notification confirms the undo

#### Scenario: Undo an addition that waits
- **WHEN** the user undoes an addition made offline that was not sent
- **THEN** the game is not in the library any more and nothing is sent

#### Scenario: Undo fails
- **WHEN** a delete request fails during Undo
- **THEN** a danger notification says the add could not be fully undone and the games that are still in the library show their state

### Requirement: Change GameNode status in batch
Change status, from the batch bar, the multi-selection detail pane or the context menu, SHALL set one status on every selected game already in the user's GameNode library, preserving collections, platforms and completion date under the server's rules. Games not in the library SHALL be skipped and counted in the result.

#### Scenario: Mixed selection
- **WHEN** three games are selected, two in the library, and the user chooses Change status › Finished
- **THEN** the two games become Finished, and the notification says the status changed for 2 games and 1 not on GameNode was skipped

#### Scenario: Offline
- **WHEN** the user changes the status of two library games while GameNode cannot be reached
- **THEN** both show the new status, and the notification says that the changes are saved here and go to GameNode later

### Requirement: Batch add shows per-game progress
Adding several games SHALL show each selected game with its outcome as it happens (waiting, adding, added, already in the library, saved for later, skipped with no GameNode match, or failed) and overall progress. Unmatched games SHALL be listed as skipped and SHALL NOT stop the others. Hiding the dialog SHALL NOT cancel the run; the remaining games SHALL keep being added and the final result SHALL be reported as a notification.

#### Scenario: Progress with a skipped game
- **WHEN** the user adds three selected games and one has no GameNode match
- **THEN** the dialog shows 2 of 3 progress, the matched games as added or adding, and the unmatched one as skipped

#### Scenario: Hide during the run
- **WHEN** the user chooses Hide while games are still being added
- **THEN** the dialog closes, the remaining games are still added, and a notification reports the outcome when the run ends

#### Scenario: Sign-out during a hidden run
- **WHEN** the account signs out or changes while a hidden run is still adding games
- **THEN** no further create request is sent, and the remaining additions wait for that account
