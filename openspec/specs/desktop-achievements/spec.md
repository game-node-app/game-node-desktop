# desktop-achievements Specification

## Purpose

Show the achievements of store games, read through the plugin of that store from the connected
account, kept on this PC for offline use. The engine holds the cache and the schedule; the plugin
holds the knowledge of its store.

## Requirements

### Requirement: Icon hosts come from the manifest

Achievement icons SHALL be fetched only over HTTPS from the hosts that the manifest of the store
names in `icon_hosts`. The library and the screens SHALL keep no host list of their own. An icon that
cannot be fetched SHALL show a placeholder and SHALL NOT hide the achievement.

#### Scenario: Steam icon from a declared host
- **WHEN** a Steam achievement icon uses HTTPS on a host in the Steam manifest
- **THEN** the icon is downloaded once, cached, and shown from the cache

#### Scenario: Host of another store
- **WHEN** an icon points to a host that only another store's manifest declares
- **THEN** it is not fetched and a placeholder is shown

#### Scenario: Redirect to an undeclared host
- **WHEN** a declared host redirects to a host that the manifest does not declare
- **THEN** the redirect is not followed and a placeholder is shown

### Requirement: Icons are fetched only for a list that is open

Icons SHALL be downloaded only for what a screen shows: the full list of a game, the diary, a recap or
the summary. They SHALL be downloaded in batches of twelve, with at most six requests at a time, over HTTPS
from the hosts of the manifest, and SHALL be shown from the local cache after that. A list that
closes SHALL start no more batches, unless the diary, a recap or the summary is open. An icon that did not
come SHALL be asked for again by the next opening. A batch SHALL stop asking after two requests in a row
without an answer. When the hosts of a batch answered nothing, the batches that wait for the same hosts
SHALL use only the local cache.

#### Scenario: The list closes early
- **WHEN** the user closes a list of 500 achievements while its first icons load
- **THEN** the batches that did not start are dropped, and the next opening asks for the missing icons

#### Scenario: The server of the icons is silent
- **WHEN** no request for an icon gets an answer
- **THEN** each batch that started ends after two requests, the other batches ask nothing, and icons in the
  cache are shown

#### Scenario: One connection breaks
- **WHEN** the connection breaks during one icon
- **THEN** the other icons of the batch are still asked for

#### Scenario: Cached icon offline
- **WHEN** a previously opened list is opened again offline
- **THEN** its icons are shown from the cache

#### Scenario: Nothing is fetched ahead
- **WHEN** no achievement list is open
- **THEN** no icon is downloaded

### Requirement: Achievement messages name the provider

Achievement messages SHALL name the entry's provider by its declared display name, and SHALL NOT
name another store. This covers the privacy, not-connected and sign-in-again messages of the detail
pane and of the full list. The surrounding text SHALL be translated.

#### Scenario: Steam privacy failure
- **WHEN** Steam does not disclose an account's achievements
- **THEN** the detail pane and the full list explain that Steam's privacy settings prevent reading
  them

#### Scenario: Provider not connected
- **WHEN** a store with achievements is not connected and a game has none stored
- **THEN** the detail pane says that connecting that store, by its display name, shows achievements

#### Scenario: Translated message
- **WHEN** the language is Brazilian Portuguese and the Steam session needs a new sign-in
- **THEN** the message is in Portuguese and names `Steam`

### Requirement: The manifest declares achievements

A store's manifest SHALL declare the `achievements.read` permission for its games to have
achievements. A store without it SHALL offer none, and its games SHALL show no achievements section.

#### Scenario: Steam declares achievements
- **WHEN** the Steam manifest has `achievements.read`
- **THEN** Steam entries can have their achievements read

#### Scenario: Provider without achievements
- **WHEN** an entry belongs to a store without that permission, as a DRM-free game
- **THEN** no read is attempted and its detail pane shows no achievements section

### Requirement: Reads are scoped and bounded

The engine SHALL ask for the achievements of a bounded batch of one store's game ids, at most 20 when
a game is selected or just exited and at most 5 in the background. It SHALL reject a result for an id
that it did not ask for, a result over its limits, and a result of an older account or of a plugin
run that has ended.

#### Scenario: Unrequested game
- **WHEN** a result holds a game id outside the batch
- **THEN** the engine drops that result and stores nothing from it

#### Scenario: Result of a previous store account
- **WHEN** a result arrives after the store account changed or signed out
- **THEN** it is discarded

#### Scenario: Slow store
- **WHEN** a store answers slowly
- **THEN** the engine spaces its background questions by the number of games in the batch

### Requirement: The Steam plugin reads through the web session

For an entry whose id is a Steam app, the Steam plugin SHALL read the achievement definitions and the
unlock state of the connected account through Steam's web interface, with a token derived from the
stored session. It SHALL NOT read Steam's local achievement files, and SHALL NOT keep the token.

#### Scenario: Connected account
- **WHEN** achievements are read while Steam is connected
- **THEN** each achievement has a stable store id, name, description, hidden flag, icon references,
  unlocked state and unlock time when Steam reports one

#### Scenario: Steam not connected
- **WHEN** Steam has no connected account
- **THEN** no request is made and installed Steam games keep working

#### Scenario: Local files present
- **WHEN** Steam's local files hold achievement data
- **THEN** they are not read for it

### Requirement: Local storage is the source of truth

Achievements SHALL be stored on this PC for one store account and one entry, and SHALL be shown
without a GameNode session, without a GameNode match, and without a reachable server.

#### Scenario: Unmatched game
- **WHEN** a Steam game has no GameNode match
- **THEN** its achievements are read, stored and shown normally

#### Scenario: GameNode unreachable
- **WHEN** GameNode cannot be reached and the store can
- **THEN** the read and the display are unaffected

#### Scenario: Another GameNode account
- **WHEN** another GameNode account signs in while the same store account stays connected
- **THEN** the stored achievements are still available

### Requirement: One game changes as a whole

The definitions and the unlock state of a game SHALL be replaced together from one complete answer. A
failed or partial answer SHALL keep the stored data and its list, and SHALL record the failure.

#### Scenario: The answer fails
- **WHEN** the store fails to answer for a game
- **THEN** that game's stored achievements and list are unchanged

#### Scenario: An achievement is gone
- **WHEN** a complete answer no longer holds a stored achievement
- **THEN** that achievement is removed for the game

#### Scenario: Same unlock again
- **WHEN** a complete answer reports an achievement as unlocked with the same unlock time
- **THEN** no duplicate record is created

### Requirement: No achievements is not a failure

The application SHALL keep apart a game with no achievements, a game never read, and a failed read,
and SHALL show each state as it is.

#### Scenario: Game has no achievements
- **WHEN** the store reports that a game has no achievements
- **THEN** the game is stored as read with none, and its detail pane shows no progress bar

#### Scenario: Not read yet
- **WHEN** a game was never read
- **THEN** its detail pane shows a loading state and does not claim that it has no achievements

#### Scenario: Failed read
- **WHEN** the last read failed
- **THEN** its detail pane shows that it could not be updated and keeps the stored data visible

### Requirement: Refresh is automatic and never blocks

Reads SHALL run outside the interface thread, one batch at a time for each store. They SHALL be asked
for when a stale game is selected, shortly after a tracked game exits, by a paced import of the
library, and by reconciliation.

#### Scenario: Selecting a stale game
- **WHEN** the user selects a game whose data is older than an hour, or whose language changed
- **THEN** the stored data is shown at once and that game is asked for first

#### Scenario: Game exits
- **WHEN** a tracked game stops running
- **THEN** that game is asked for once, a short moment later

#### Scenario: Large library
- **WHEN** a library holds thousands of games
- **THEN** background reads are paced by the number of games, the window stays responsive, and a new
  import resumes without asking again for the games that are fresh

#### Scenario: Rate limited
- **WHEN** the store reports rate limiting
- **THEN** background reads pause, the pause grows up to an hour, and the stored data stays visible

#### Scenario: Reconciliation
- **WHEN** reconciliation runs
- **THEN** it asks for a game whose list is older than seven days, whose last attempt to find none is
  older than thirty days, or whose failure is old enough to try again

### Requirement: Failures keep the stored data

A failed read SHALL keep the stored achievements visible and SHALL record the failure category
without a secret. An expired session SHALL make the store account expired and SHALL stop the reads of
that store. A game whose details are private SHALL be reported as a privacy failure.

#### Scenario: Store unreachable
- **WHEN** the store cannot be reached
- **THEN** the stored achievements stay visible with their last successful time

#### Scenario: Session expired
- **WHEN** the store refuses the session
- **THEN** the account becomes expired, the reads stop, and the stored achievements stay visible

#### Scenario: Private details
- **WHEN** the store does not disclose the achievements of the account
- **THEN** the detail pane explains that the privacy setting of that store prevents reading them

#### Scenario: Secret-free diagnostics
- **WHEN** a read fails
- **THEN** the log, the errors and the snapshots hold no credential, token or full store response

### Requirement: The store account owns its achievements

An explicit sign-out, and the replacement of the store account by another one, SHALL delete the
stored achievements of the previous account. An expired session and an unreachable store SHALL NOT
delete them.

#### Scenario: Sign-out
- **WHEN** the user signs out of Steam
- **THEN** that account's achievements are deleted and no longer shown

#### Scenario: Another store account connects
- **WHEN** a check finds a different Steam account
- **THEN** the previous account's achievements are deleted before the new ones are shown

#### Scenario: Session expires
- **WHEN** the session expires
- **THEN** the stored achievements stay available

### Requirement: The detail pane shows a summary

For an entry with achievements, the detail pane SHALL show the unlocked count of the total, a progress
indication that does not depend on colour, the most recent unlock and the time of the last update,
from local data. It SHALL offer the full list by pointer and by keyboard.

#### Scenario: Offline
- **WHEN** the PC has no network and the game has stored achievements
- **THEN** the detail pane shows its summary from the stored data

#### Scenario: Not connected and nothing stored
- **WHEN** the store is not connected and the game has none stored
- **THEN** the detail pane explains that connecting that store shows achievements

### Requirement: The full list

The full list SHALL open in a movable, resizable window that stays responsive for large games. It
SHALL show unlocked achievements first in the default order, newest first, then the locked ones, and
SHALL offer all, unlocked or locked only. The window SHALL close on `Esc`.

#### Scenario: Open and close
- **WHEN** the user opens the full list and presses `Esc`
- **THEN** the window closes

#### Scenario: Unlock without a time
- **WHEN** an unlocked achievement has no unlock time
- **THEN** it is listed after those with a time and shows no date

#### Scenario: Language
- **WHEN** the language is English or Brazilian Portuguese
- **THEN** the interface is translated and the achievements are asked for in that language, with the
  store's own fallback

### Requirement: A hidden achievement does not spoil

A locked achievement that the store marks as hidden SHALL show a generic label and no store
description until it is unlocked.

#### Scenario: Locked hidden achievement
- **WHEN** the list holds a locked hidden achievement
- **THEN** its name and description are replaced by generic text

#### Scenario: Unlocked hidden achievement
- **WHEN** a hidden achievement is unlocked
- **THEN** its name and description are shown

### Requirement: Summary and filter counts

The full list SHALL show the unlocked count of the total as a count, a percentage and a progress bar.
Each filter SHALL show how many achievements it holds, and the window SHALL show when the list was
last read from the store, relative to now.

#### Scenario: Summary
- **WHEN** a game has 58 achievements and 31 are unlocked
- **THEN** the window shows 31 of 58 unlocked and 53%, and the filters show All 58, Unlocked 31 and
  Locked 27

#### Scenario: Read time
- **WHEN** the stored list was read from the store five minutes ago
- **THEN** the window says it was updated from that store 5 minutes ago

### Requirement: Global rarity

For a store that publishes it, the application SHALL store each achievement's global unlock
percentage and show it in the full list. An achievement unlocked by fewer than 10% of the players
SHALL be marked Rare. A rarity that cannot be read SHALL NOT fail the read; the previous value SHALL
be kept and the list SHALL be shown.

#### Scenario: Steam rarity
- **WHEN** Steam reports that 4.2% of the players unlocked an achievement
- **THEN** its row says Rare · 4.2% of players

#### Scenario: Rarity unavailable
- **WHEN** the global percentages fail while the unlock state is read
- **THEN** the achievements are stored and shown, and the previous rarity values are kept

#### Scenario: Store without rarity
- **WHEN** the store publishes no global percentages
- **THEN** the rows show no rarity and the rarity sorts are not offered

### Requirement: Sort the list

The full list SHALL offer most recent (the default), rarest first, most common first, and name.
Achievements without rarity SHALL sort after those with it. The chosen sort SHALL apply inside the
active filter.

#### Scenario: Rarest first
- **WHEN** the user chooses Rarest on a list with rarity
- **THEN** the achievements are ordered from the lowest to the highest percentage, unlocked and
  locked together

#### Scenario: Hidden stays hidden when sorted
- **WHEN** the list is sorted by name and holds a locked hidden achievement
- **THEN** it is placed by its generic label and keeps its text hidden

### Requirement: Open the store page of the game

When the manifest of the store names an achievements page for the game, the full list SHALL offer
opening it in the browser of the system. A failure to open it SHALL show a localized error and keep
the list open.

#### Scenario: Open in Steam
- **WHEN** the user chooses Open in Steam on a Steam game's list
- **THEN** the browser opens that game's Steam achievements page

#### Scenario: Browser fails
- **WHEN** no browser can be opened
- **THEN** a localized error is shown and the list stays open

### Requirement: Achievements are not sent to GameNode

The application SHALL NOT send achievement definitions, unlock states or counts to GameNode, whether
Sync with GameNode is on or off.

#### Scenario: Sync enabled
- **WHEN** Sync with GameNode is on and achievements are read
- **THEN** no request carrying achievement data goes to GameNode

### Requirement: The full list names its game
The window with the full list of achievements SHALL show the title of its game, also when the library does
not show this game now.

#### Scenario: The game leaves the view
- **WHEN** the window is open and a filter or a search removes the game from the library view
- **THEN** the window still shows the title of the game

### Requirement: A refresh keeps the other waiting reads
Refreshing the achievements of a game SHALL ask for that game first and SHALL keep every other game that waits. A game selected after a refresh, also while a read is running or the store is not connected, SHALL move ahead of the background reads and SHALL NOT take the place of another waiting game.

#### Scenario: Refresh and select during a read
- **WHEN** a background read is running, the user refreshes one game and then selects another waiting game
- **THEN** both are asked for before the background games, and every other waiting game is still asked for
