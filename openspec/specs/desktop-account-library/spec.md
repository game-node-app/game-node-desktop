# desktop-account-library Specification

## Purpose

Let the user add detected games to their GameNode library, with a status and collections they choose, through the API the web uses, with explicit editing of existing entries for store-detected games only.

## Requirements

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

### Requirement: Multi-add never overwrites an existing entry
The application SHALL check that the game is not already in the user's GameNode library immediately before creating an entry, and SHALL NOT send a create request for a game that is. Existing entries SHALL only be edited through the explicit single-game Edit flow. Multi-add SHALL NOT change them.

#### Scenario: Added elsewhere while the dialog was open
- **WHEN** the game was added on the web after the dialog opened and the user confirms
- **THEN** the application does not send the create request and shows the existing status

### Requirement: Add several games at once
With several matched entries selected, Add to GameNode SHALL apply one status and set of collections to every selected game that is not already in the user's GameNode library. The result SHALL be shown as a notification saying how many games were added, already present, saved for later, skipped or failed, with Undo and View on GameNode when at least one game was added.

#### Scenario: Mixed multi-selection
- **WHEN** the user adds five selected games, one of which is already in their GameNode library and one unmatched
- **THEN** the three other games are added, the existing entry is unchanged, the unmatched game is skipped, and the summary reports each outcome

### Requirement: Never add automatically
The application SHALL add a game to the user's GameNode library only after the user confirms the Add to GameNode dialog. Scanning, matching, launching and signing in SHALL NOT add games.

#### Scenario: Scan a new library
- **WHEN** a first scan detects and matches many games
- **THEN** none of them are added to the user's GameNode library

### Requirement: Cache the account library
With a verified session, the application SHALL read every entry of the user's GameNode library, with its status and collections, at sign-in verification and at each rescan, and SHALL keep the last complete read per account. A failed or partial read SHALL keep the previous cache. After a read without an answer, the application SHALL read again after waits that grow to about 5 minutes, at once when the connection is back, and not before a time that GameNode named. After any add, edit, status change, collection change or undo, the affected games SHALL be refreshed.

#### Scenario: Offline after a read
- **WHEN** the application starts offline after a complete read
- **THEN** the GameNode status column, status filter, collection scopes and detail pane show the cached state

#### Scenario: Partial read
- **WHEN** reading the account library fails on its third page
- **THEN** the previous cache stays unchanged, and the read is tried again after a short wait

#### Scenario: Refused read
- **WHEN** GameNode refuses the read, or its answer cannot be read
- **THEN** the previous cache stays unchanged and the read is retried at the next rescan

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

### Requirement: Add to a collection
Add to collection, from the context menu or the multi-selection detail pane, SHALL list the user's collections and add every selected game already in the GameNode library to the chosen one, keeping its status and existing collections. It SHALL be disabled with "Add to GameNode first" when no selected game is in the library.

#### Scenario: Add one game to a collection
- **WHEN** the user chooses Add to collection › Coop no sofá on a game in the library
- **THEN** the game is in that collection, its status is unchanged, and a notification confirms it

#### Scenario: Game not in the library
- **WHEN** the user opens Add to collection on a game not in the GameNode library
- **THEN** the item is disabled with "Add to GameNode first"

### Requirement: Open GameNode pages
Edit on GameNode SHALL open the game's page on the GameNode website, and View on GameNode SHALL open the user's library page, in the default browser. The website address SHALL be the official one unless overridden for development.

#### Scenario: Edit on GameNode
- **WHEN** the user chooses Edit on GameNode for a matched game
- **THEN** the browser opens that game's GameNode page

#### Scenario: Browser fails
- **WHEN** no browser can be opened
- **THEN** a localized error is shown and nothing else changes

### Requirement: Collection sizes in the add dialog
The add and edit dialog SHALL show, next to each of the user's collections, how many games it holds, counted from the last complete read of the user's GameNode library. When no complete read exists, counts SHALL be hidden rather than shown as zero.

#### Scenario: Counts from the cached library
- **WHEN** the user opens Add to GameNode and the cached library has nine entries in "Backlog curto"
- **THEN** "Backlog curto" shows 9 games

#### Scenario: No complete read
- **WHEN** the account library has never been read completely on this PC
- **THEN** the collections are listed without counts

### Requirement: Create a collection from the add dialog
The add and edit dialog SHALL let the user create a new collection by name through GameNode's collection API without closing the dialog. The new collection SHALL appear selected in the list. A failed creation SHALL keep the typed name and the dialog's other choices and show a localized error. Creating a collection SHALL NOT add or edit any game until the user confirms the dialog.

#### Scenario: Create and select
- **WHEN** the user chooses New collection, types "Coop no sofá" and confirms the name
- **THEN** the collection is created on GameNode, appears in the list checked with no games, and no game has been added yet

#### Scenario: Creation fails
- **WHEN** creating the collection fails or GameNode cannot be reached
- **THEN** an error is shown, the typed name is kept for retry, and the chosen status and collections are unchanged

#### Scenario: Collection limit reached
- **WHEN** GameNode refuses the new collection because the account reached its collection limit
- **THEN** the error says the collection limit was reached, and the dialog's choices are unchanged

#### Scenario: Blank name
- **WHEN** the name is empty or only spaces
- **THEN** the create action is disabled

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
