# desktop-achievements Specification

## Purpose

Show the achievements of store games, read from the connected store account and kept for offline use.

## Requirements

### Requirement: Icon hosts come from the store descriptor
The application SHALL fetch achievement icons only over HTTPS from the image hosts in the descriptor of the store that provides those achievements. The library and the screens SHALL keep no store-specific host list of their own.

#### Scenario: Steam icon from a declared host
- **WHEN** a Steam achievement icon uses HTTPS on a host in the Steam descriptor
- **THEN** the icon is downloaded once, cached, and shown from the local cache

#### Scenario: Host declared by another store
- **WHEN** a provider's achievement icon points to a host declared only by a different store's descriptor
- **THEN** it is not fetched and a placeholder is shown

#### Scenario: Redirect to an undeclared host
- **WHEN** a declared icon host redirects to a host the same descriptor does not declare
- **THEN** the redirect is not followed and a placeholder is shown

### Requirement: Achievement messages name the provider
Achievement status messages SHALL name the entry's provider by its display name and SHALL NOT name a different store. This covers the privacy, not-connected and sign-in-again messages in the detail pane and the full list. The provider name SHALL be shown as declared, and the surrounding text SHALL be translated.

#### Scenario: Steam privacy failure
- **WHEN** Steam does not disclose an account's achievements
- **THEN** the detail pane and the full list explain that Steam's privacy settings prevent reading them

#### Scenario: Provider not connected
- **WHEN** a provider with an achievement backend is not connected and a game has no stored achievements
- **THEN** the detail pane says that connecting that provider, by its display name, shows achievements

#### Scenario: Translated message
- **WHEN** the application language is Brazilian Portuguese and the Steam session needs a new sign-in
- **THEN** the message is in Portuguese and names `Steam`

### Requirement: Stores declare achievements
A store descriptor SHALL state whether the store has achievements. A store without them SHALL offer none.

#### Scenario: Steam declares achievements
- **WHEN** the Steam descriptor declares achievements
- **THEN** Steam entries are eligible for achievement reads

#### Scenario: Provider without achievements
- **WHEN** an entry belongs to a provider with no achievement backend, such as a DRM-free game
- **THEN** no achievement read is attempted and its detail pane shows no achievements section

### Requirement: Achievement reads are scoped and bounded
The engine SHALL request achievements for a bounded batch of one store's game ids. It SHALL reject results for ids it did not request, results over its limits, and results fenced out by a newer account or profile.

#### Scenario: Unrequested game
- **WHEN** a result contains a game id outside the requested batch
- **THEN** the engine rejects that result and stores nothing from it

#### Scenario: Result from a previous store account
- **WHEN** a result arrives after the store account changed or signed out
- **THEN** it is discarded

### Requirement: Steam achievements come from the web session
For an entry whose game id is a Steam app, the Steam integration SHALL read achievement definitions and the connected account's unlock state using a short-lived token derived from the stored session. It SHALL NOT read Steam's local achievement files, and SHALL NOT persist the token.

#### Scenario: Connected account
- **WHEN** achievements are read for a game while Steam is connected
- **THEN** each achievement has a stable store id, name, description, hidden flag, icon references, unlocked state and any unlock time Steam reports

#### Scenario: Steam not connected
- **WHEN** Steam has no connected account
- **THEN** no achievement request is made and installed Steam games continue to work

#### Scenario: Local files present
- **WHEN** Steam's `appcache/stats` files exist on this PC
- **THEN** they are not opened

### Requirement: Local storage is the source of truth
Achievements SHALL be stored locally, keyed by provider entry and store account. Reading and displaying them SHALL require neither a GameNode session, nor a GameNode match, nor a reachable GameNode server.

#### Scenario: Unmatched game
- **WHEN** a Steam game has no GameNode match
- **THEN** its achievements are read, stored and shown normally

#### Scenario: GameNode unreachable
- **WHEN** GameNode cannot be reached and Steam can
- **THEN** achievement refresh and display are unaffected

#### Scenario: Different GameNode account
- **WHEN** another GameNode account signs in on this PC while the same Steam account stays connected
- **THEN** the same local achievements remain available

### Requirement: Achievement updates are atomic per game
A game's definitions and unlock state SHALL be replaced together from one complete read. A failed or partial read SHALL leave that game's previous data unchanged and SHALL record the failure category.

#### Scenario: Unlock state fails after definitions succeed
- **WHEN** Steam returns definitions but the unlock state request fails
- **THEN** the game's previously stored achievements are unchanged

#### Scenario: Definitions change
- **WHEN** a complete read no longer contains a previously stored achievement
- **THEN** that achievement is removed for the game

#### Scenario: Previously unlocked achievement stays unlocked
- **WHEN** a complete read reports an achievement as unlocked with the same unlock time
- **THEN** no duplicate or additional record is created for it

### Requirement: Games without achievements are distinguished
The application SHALL record a successful result of no achievements separately from never checked and from failed, and SHALL show each state accurately.

#### Scenario: Game has no achievements
- **WHEN** Steam reports that a game has no achievements
- **THEN** the game is recorded as checked with none, and its detail pane shows no progress bar

#### Scenario: Not checked yet
- **WHEN** a game has never been read
- **THEN** its detail pane shows a loading state and does not claim that it has no achievements

### Requirement: Refresh is automatic and never blocks the app
Achievement reads SHALL run off the UI thread, serialized per provider, and SHALL be requested when a stale game is selected, after a tracked game exits, by a paced library import, and by reconciliation of stale games at least every seven days.

#### Scenario: Selecting a stale game
- **WHEN** the user selects a game whose achievements are stale
- **THEN** cached data is shown immediately and that game is refreshed ahead of queued background work

#### Scenario: Game exits
- **WHEN** a tracked Steam game stops running
- **THEN** that game is refreshed once after a short settling interval

#### Scenario: Large library
- **WHEN** a library holds thousands of Steam games
- **THEN** background reads are paced, the app stays responsive, and the import resumes after a restart without re-reading fresh games

#### Scenario: Rate limited
- **WHEN** Steam reports rate limiting after bounded retries
- **THEN** background reads pause and resume later while cached data stays visible

### Requirement: Failures are categorized and preserve the cache
A failed read SHALL keep cached data visible and SHALL report a category without secrets. An expired session SHALL follow the existing store-account expiry behavior, and private game details SHALL be reported as a privacy failure.

#### Scenario: Steam unreachable
- **WHEN** Steam cannot be reached
- **THEN** cached achievements stay visible with their last successful update time

#### Scenario: Session expired
- **WHEN** Steam rejects the token
- **THEN** the account becomes expired, background reads stop, and cached achievements stay visible

#### Scenario: Private game details
- **WHEN** Steam does not disclose the account's achievements
- **THEN** the detail pane explains that the Steam privacy setting prevents reading them

#### Scenario: Secret-free diagnostics
- **WHEN** an achievement read fails
- **THEN** logs, errors and snapshots contain no cookie, token or full store response

### Requirement: Store account changes clear achievements
Explicit store sign-out, and replacement by a different store account, SHALL delete the previous account's stored achievements. Session expiry and unreachability SHALL NOT delete them.

#### Scenario: Sign-out
- **WHEN** the user signs out of Steam
- **THEN** that account's achievements are deleted and no longer shown

#### Scenario: Different Steam account connects
- **WHEN** a refresh identifies a different Steam account
- **THEN** the previous account's achievements are deleted before the new account's are shown

#### Scenario: Session expires
- **WHEN** the Steam session expires
- **THEN** stored achievements remain available

### Requirement: Detail pane shows an achievement summary
For an entry with an achievement backend, the detail pane SHALL show unlocked count, total, a progress indication not conveyed by color alone, the most recent unlock, and the last update time, read from local data. It SHALL offer opening the full list by keyboard and pointer.

#### Scenario: Offline
- **WHEN** the PC has no network and a game has cached achievements
- **THEN** the detail pane shows its summary from the cache

#### Scenario: Steam not connected and nothing cached
- **WHEN** Steam is not connected and a Steam game has no stored achievements
- **THEN** the detail pane explains that connecting Steam shows achievements

### Requirement: Full achievement list
The application SHALL show every achievement of a game in a movable, resizable window whose list stays responsive for large games. It SHALL show unlocked achievements first, newest first, followed by locked achievements, and SHALL allow showing all, unlocked or locked only.

#### Scenario: Open and close
- **WHEN** the user opens the full list and presses Escape
- **THEN** the window closes and focus returns to the control that opened it

#### Scenario: Unlock without a time
- **WHEN** an unlocked achievement has no unlock time
- **THEN** it is listed as unlocked after those with known times and shows no date

#### Scenario: Translated interface
- **WHEN** the application language is English or Brazilian Portuguese
- **THEN** interface text is translated and achievement text is requested in that language, with Steam's fallback shown when no translation exists

### Requirement: Hidden achievements do not spoil
A locked achievement that the store marks as hidden SHALL show a generic label and no store description until it is unlocked.

#### Scenario: Locked hidden achievement
- **WHEN** the list includes a locked hidden achievement
- **THEN** its name and description are replaced by generic text

#### Scenario: Unlocked hidden achievement
- **WHEN** a hidden achievement is unlocked
- **THEN** its real name and description are shown

### Requirement: Achievement icons are cached locally
Icons SHALL be downloaded only when a game's achievements are viewed, only over HTTPS from trusted store image hosts, and served from the local cache. A missing icon SHALL show a placeholder and SHALL NOT affect the list.

#### Scenario: Cached icon offline
- **WHEN** a previously viewed game's list is opened offline
- **THEN** its icons are shown from the cache

#### Scenario: Untrusted icon host
- **WHEN** an icon reference points outside the trusted hosts or is not HTTPS
- **THEN** it is not fetched and a placeholder is shown

### Requirement: Achievements are not reported to GameNode
The application SHALL NOT send achievement definitions, unlock state or derived counts to GameNode, regardless of the Sync with GameNode setting.

#### Scenario: Sync enabled
- **WHEN** Sync with GameNode is on and achievements are refreshed
- **THEN** no request containing achievement data is made to GameNode

### Requirement: Achievement list summary and filter counts
The full achievement list SHALL show how many achievements are unlocked out of the total, as a count, a percentage and a progress bar. Each filter (all, unlocked, locked) SHALL show how many achievements it contains. The refresh time of the stored list SHALL be shown relative to now.

#### Scenario: Summary
- **WHEN** a game has 58 achievements and 31 are unlocked
- **THEN** the list shows 31 of 58 unlocked, 53%, and the filters show All 58, Unlocked 31 and Locked 27

#### Scenario: Refresh time
- **WHEN** the stored list was last refreshed from Steam five minutes ago
- **THEN** the window says it was updated from Steam 5 minutes ago

### Requirement: Global achievement rarity
For providers that publish it, the application SHALL store each achievement's global unlock percentage with the game's achievements and show it in the full list. Achievements unlocked by fewer than 10% of players SHALL be marked rare. A rarity that cannot be read SHALL NOT fail the achievement refresh; the list SHALL be shown without rarity.

#### Scenario: Steam rarity
- **WHEN** Steam reports that 4.2% of players unlocked an achievement
- **THEN** its row says Rare · 4.2% of players

#### Scenario: Rarity unavailable
- **WHEN** the global percentages request fails while the unlock state is read successfully
- **THEN** the achievements are stored and shown with no rarity, and the previous rarity values are kept if any

#### Scenario: Provider without rarity
- **WHEN** the game's provider does not publish global percentages
- **THEN** rows show no rarity and the rarity sorts are not offered

### Requirement: Sort the achievement list
The full list SHALL offer sorting by most recent (the default order: unlocked newest first, then locked), rarest first, most common first, and name. Achievements without rarity SHALL sort after those with rarity. The chosen sort SHALL apply within the active filter.

#### Scenario: Rarest first
- **WHEN** the user chooses Rarest on a list with rarity
- **THEN** achievements are ordered from the lowest to the highest global percentage, unlocked and locked together

#### Scenario: Hidden achievements stay hidden when sorted
- **WHEN** the list is sorted by name and includes a locked hidden achievement
- **THEN** it is placed by its generic label and its name and description stay hidden

### Requirement: Open the provider's achievements page
When the provider has a public achievements page for the game, the full list SHALL offer opening it in the default browser.

#### Scenario: Open in Steam
- **WHEN** the user chooses Open in Steam on a Steam game's achievement list
- **THEN** the default browser opens that game's Steam achievements page

#### Scenario: Browser fails
- **WHEN** no browser can be opened
- **THEN** a localized error is shown and the list stays open
