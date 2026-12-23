# desktop-library Specification

## Purpose

Keep one local library of the games installed on this PC, from every loaded provider, and let the user browse, select and act on them in a native desktop view that opens from local data.

## Requirements

### Requirement: Library entries are keyed by provider
Each detected game SHALL be one library entry with the key `<provider>:<id>`. The same game found by two providers SHALL be two entries. A later scan SHALL update an entry with the same key and SHALL NOT duplicate it.

#### Scenario: Rescan an unchanged PC
- **WHEN** a scan finds the same installed games as the previous one
- **THEN** the library shows the same entries, with their matches and covers kept

#### Scenario: Game moved to another library folder
- **WHEN** a Steam game's install folder changes between scans
- **THEN** its entry keeps its key, match and cover, and shows the new folder

### Requirement: Scans run on start, window open and demand
The application SHALL scan all loaded providers when it starts, when the window is opened, when the user asks for a rescan, and every 30 minutes while it runs in the background. Scans SHALL run off the UI thread. Only one scan SHALL run at a time, and a request made during a scan SHALL cause one more scan after it. The UI SHALL show that a scan is running and, for each provider and the DRM-free folders, whether it is waiting, scanning or done and how many games it has found so far.

#### Scenario: Rescan on demand
- **WHEN** the user chooses Rescan from the library header, the app menu, the command palette or its keyboard shortcut
- **THEN** a scan runs while the library stays usable, and new or removed games appear when it ends

#### Scenario: Repeated requests
- **WHEN** several rescans are requested while a scan is running
- **THEN** at most one further scan runs after the current one

#### Scenario: Game installed while GameNode is in the background
- **WHEN** the user installs a Steam game while GameNode runs in the background with its window closed
- **THEN** the game is in the library and tracked after the next periodic scan, without the window being opened

#### Scenario: Scanning progress
- **WHEN** a scan is running with Steam done, Epic scanning and DRM-free folders waiting
- **THEN** the scanning panel shows each source with its state and found count, and the rows already known stay usable below it

### Requirement: Grid and list views
The signed-in main view SHALL show the library as a cover grid or a list, which the user can switch between with the segmented control or Ctrl+L. Both views SHALL virtualize their visible rows so that only the entries inside the viewport (plus a bounded overscan) are drawn. Grid tiles SHALL have a fixed size and show the cover, title, playtime or install state, and indicators for installed, running, family-shared, favorite and hidden. The list SHALL show a selection checkbox, cover, title with its subtitle, store, GameNode status, match, playtime, last session and favorite, and its column headers SHALL sort by their column. Each entry SHALL show its GameNode cover when one is cached and a titled placeholder otherwise. Cached covers and detail-pane landscape artwork SHALL be decoded by a worker, so that image loading never blocks the UI thread, and the number of decoded pictures in memory SHALL be bounded.

#### Scenario: Switch views
- **WHEN** the user switches from grid to list
- **THEN** the same entries, filter, sort, grouping and selection are shown as a virtualized list

#### Scenario: No cover available
- **WHEN** an entry is unmatched or its cover is not cached
- **THEN** it shows a placeholder with the detected title

#### Scenario: Installed and shared indicators
- **WHEN** the list shows an installed entry and a family-shared entry
- **THEN** each row identifies its installed or family-shared state with text or an icon

#### Scenario: Running tile
- **WHEN** a game is running
- **THEN** its tile shows a Running badge with the session time and its row shows Running in place of its last session

#### Scenario: Sort from a column header
- **WHEN** the user clicks the Time column header in the list, then clicks it again
- **THEN** rows sort by playtime most first, then least first, and the header shows the sort direction

#### Scenario: Scroll a large library with cached covers and artwork
- **WHEN** the user scrolls rapidly through hundreds of games in grid or list view or selects a game with high-resolution landscape artwork
- **THEN** only viewport-visible rows are drawn, covers and artwork decode off the UI thread, and scrolling remains responsive without unbounded memory growth

### Requirement: Filter, search and sort
The sidebar SHALL offer scopes and store shortcuts as described by "Sidebar scopes and store shortcuts". The toolbar SHALL offer title search, a filter popover with availability, store, shortcuts (favorites only, running only, show hidden), match state, GameNode status, playtime, history, last session, release decade and date added facets, and active-filter chips. Store, match state and GameNode status SHALL allow several choices, which are alternatives within their facet. The user SHALL be able to sort by title, store, match status, GameNode status, release year, playtime, last played or date added, ascending or descending, from the Sort menu, the list headers or Shift+S for the direction.

#### Scenario: Filter by provider and search
- **WHEN** the user selects Steam under Stores in the sidebar and types part of a title
- **THEN** only Steam entries whose detected or matched title contains that text are shown

#### Scenario: Combine facets
- **WHEN** the user selects Installed and In library in Availability, Last session: 30 days, and a release decade
- **THEN** only entries matching at least one selected availability fact and every other active facet are shown

#### Scenario: Availability facts are alternatives
- **WHEN** Installed and Family shared are both selected
- **THEN** entries that are installed, family shared, or both are shown

#### Scenario: Several stores
- **WHEN** Steam and Epic are both checked in the Store facet
- **THEN** entries from either store are shown and no store item in the sidebar is highlighted

#### Scenario: Match-state facets
- **WHEN** the user selects Needs review
- **THEN** only entries whose match is ambiguous are shown, and Marked as not a game remains a separate choice

#### Scenario: GameNode status facet
- **WHEN** the user checks Playing and Not on GameNode
- **THEN** entries whose game is in the GameNode library as Playing and entries not in it (including unmatched entries) are shown

#### Scenario: Play history facets
- **WHEN** the user selects History: Never played and Playtime: Any
- **THEN** only entries whose selected playtime source reports zero are shown, and entries with unknown playtime are not presented as unplayed

#### Scenario: Release decades follow the library
- **WHEN** the library has games from the 2000s and 2020s only
- **THEN** the Release facet offers Any, 2020s and 2000s, plus Before 1990 or Unknown only when they have games

#### Scenario: Sort by a new key
- **WHEN** the user chooses Playtime
- **THEN** rows are ordered by playtime with the most played first by default, and entries with unknown playtime come last

#### Scenario: Sort by GameNode status
- **WHEN** the user sorts by GameNode status
- **THEN** rows order Playing, Ongoing, Planned, Finished, Dropped, in library without status, then not on GameNode, with ties by title

#### Scenario: Choosing a key uses its natural direction
- **WHEN** the user chooses Release year, Last played or Date added
- **THEN** the order starts newest first, while choosing Title or Store starts A → Z

#### Scenario: Sort direction
- **WHEN** the user changes the sort direction
- **THEN** only the leading order flips, the direction control names the resulting order for the chosen key, and ties keep their deterministic order

#### Scenario: Nothing matches
- **WHEN** the filters and search exclude every entry
- **THEN** the view states that nothing matches, says how many filters may be hiding results, and offers Clear filters and Search GameNode

#### Scenario: No provider declares shared access
- **WHEN** no loaded provider declares shared access, such as on a platform where Steam is not loaded
- **THEN** the availability facet offers only Installed and Owned

### Requirement: Filter feedback and clearing
The library SHALL show how many entries the active filters and search leave, SHALL show one removable chip per active facet, and SHALL offer a single action that clears all filters. Every filter option SHALL show how many entries it would leave given the scope, the search and every other active facet. The Filters button SHALL show the number of active facets. Clearing filters SHALL NOT clear the search text unless the user chooses the search-specific action.

#### Scenario: Active filters
- **WHEN** several filters are active
- **THEN** each has a chip, the Filters button shows their number, and the header shows the filtered count out of the total

#### Scenario: Remove one filter
- **WHEN** the user removes one chip
- **THEN** only that facet is cleared and the rows update

#### Scenario: Clear all
- **WHEN** the user chooses Clear filters
- **THEN** every filter returns to its default and the search text stays as it was

#### Scenario: Faceted counts
- **WHEN** Store: Steam is active and the user looks at the Match facet
- **THEN** each match option shows how many Steam entries it would leave, and the Store options show counts computed without the Store facet

#### Scenario: Counts never promise hidden rows
- **WHEN** a filter hides most of a store's games
- **THEN** the sidebar count for that store matches the rows the view would show for it

#### Scenario: Search a filter
- **WHEN** the user types "steam" in the popover's filter search
- **THEN** only options and sections whose label contains it stay visible

#### Scenario: No installed games
- **WHEN** Installed is the only availability fact selected and no entry is installed
- **THEN** the view explains that no games are installed for the selected store instead of showing a generic no-match message

### Requirement: Empty library guidance
When the installed scan and the catalog find no games, the library SHALL show a first-run guide with three steps (sign in to GameNode, connect a store, add a DRM-free folder), each showing whether it is done and offering its action, and SHALL offer Rescan. When the Installed filter hides every entry but the library has games, the view SHALL offer to show all games. On Windows the empty library SHALL explain that local DRM-free games can be added from a folder or an executable without selecting a GameNode match first.

#### Scenario: No supported store found
- **WHEN** a scan completes with no installed or catalog games from any provider
- **THEN** the library shows the first-run guide with sign-in marked done for a signed-in user and offers Connect and Choose folder

#### Scenario: No installed games but owned games
- **WHEN** the Installed filter is on and the library has owned or family-shared games but none installed
- **THEN** the library explains that nothing is installed and offers to show all games

#### Scenario: Empty Steam library
- **WHEN** Steam is connected and the account owns and shares no games
- **THEN** the library says that the Steam library is empty and offers Rescan

### Requirement: Keyboard navigation and multi-select
The library SHALL support keyboard navigation in both views, opening the selected game's details, Play from the keyboard, and multi-select with Ctrl/Shift and the mouse or keyboard, the list checkboxes, Ctrl+A to select every visible row and Esc to clear the selection. Focus SHALL always be visible.

#### Scenario: Browse by keyboard
- **WHEN** the user moves through the grid with the arrow keys and presses Enter
- **THEN** the focused game is selected and launched when Play is available, or its detail pane opens

#### Scenario: Select several games
- **WHEN** the user extends the selection with Shift or Ctrl
- **THEN** several entries are selected, the batch bar appears, and actions that apply to several games are offered for all of them

#### Scenario: Select all and clear
- **WHEN** the user presses Ctrl+A and then Esc
- **THEN** every visible row of expanded groups is selected, then the selection is cleared

### Requirement: Context menus
Each entry SHALL have a context menu, opened by right-click or the keyboard menu key, grouped into play, GameNode, organization, tools and danger sections, with the actions available for that entry: Play, Install (omitted when the provider has no install action, such as DRM-free entries), Open install folder (installed entries), Add to GameNode or Edit on GameNode, Match or Change match, Add to or Remove from favorites, Add to collection, Game tools, Local save protection, View achievements, Hide from library or Show in library, Game settings and Locate executable (DRM-free), and Remove from library (DRM-free). With several entries selected, the menu SHALL offer only the actions that work on several games.

#### Scenario: Context menu on one game
- **WHEN** the user opens the context menu on a matched, installed Steam game that is in the GameNode library
- **THEN** Play, Open install folder, Edit on GameNode, Change match, the favorite action, Add to collection, Game tools, View achievements and Hide from library are offered

#### Scenario: Context menu on a DRM-free game
- **WHEN** the user opens the context menu on a DRM-free game
- **THEN** Play, Game tools, Game settings, Locate executable, Remove from library, Local save protection, Match or Change match, and Add to GameNode are offered, and Install is not shown

#### Scenario: Context menu on a multi-selection
- **WHEN** several games are selected
- **THEN** single-game actions such as Play, Game tools and Change match are not offered, while Add to GameNode, Change status, favorites, Add to collection and Hide from library are

### Requirement: Detail pane
Selecting one entry SHALL show a detail pane with a hero image, title, store and release year, the primary Play or Install action, a favorite toggle, a more-actions menu, state pills (installed or not, match, DRM-free, saves protected), stat cards (playtime with its source, last session, achievements or saves), and sections for On GameNode (status and collections), Match, Achievements (when the provider has an achievement backend), On this PC (install folder and playtime counter) and Game tools. When the entry's provider has no install action (such as DRM-free games), the Install button and its reason SHALL be omitted. Other actions SHALL be disabled with a reason when unavailable, including "Running" for Play and for mutating game tools. For an entry not installed on this PC, the install folder SHALL be replaced by a not-installed statement. A family-shared entry SHALL identify Steam Family as its access.

#### Scenario: Unmatched game
- **WHEN** the selected game has no GameNode match
- **THEN** the pane shows the no-match notice with Match and Not a game, Play and Game tools stay available, and Add to GameNode is disabled until a match is chosen

#### Scenario: Running game
- **WHEN** the selected game is running
- **THEN** the pane shows Running with the session time in place of Play, Play is unavailable with a reason saying the game is already running, and opening Game tools disables install, update and uninstall actions until the game exits

#### Scenario: DRM-free game details omit Install
- **WHEN** a DRM-free game is selected
- **THEN** the detail pane shows Play, Game tools and DRM-free actions, its launch configuration and save protection, without rendering an Install button or a "no install action" caption

#### Scenario: Game with OptiScaler installed
- **WHEN** the selected game has OptiScaler installed
- **THEN** the detail pane displays the installed tool summary (such as `OptiScaler v0.7.9 (dxgi.dll)`) and opening `Game tools…` shows the installed state, version switcher, proxy DLL selector, and `Uninstall` action

#### Scenario: Not installed
- **WHEN** an owned or family-shared Steam game is selected and it is not installed
- **THEN** the pane offers Install as its primary action and says it is not installed on this PC instead of showing an install folder

#### Scenario: Family-shared details
- **WHEN** a family-shared Steam game is selected
- **THEN** the pane identifies it as shared through Steam Family and explains that playtime and achievements are the user's own

#### Scenario: Change status from the pane
- **WHEN** the selected game is in the GameNode library and the user picks Finished in its status select
- **THEN** the entry's GameNode status is updated without opening the add dialog, and its list row shows Finished

#### Scenario: Owned game of a store without shared access
- **WHEN** an owned game of a store that declares no shared access is selected
- **THEN** the pane shows no shared-access line and no text naming another store

### Requirement: Play and Install actions
Play and Install SHALL use the provider's launch and install rules. Double-clicking an entry or pressing Enter on a focused/selected entry in grid or list view SHALL select it and trigger Play when available, or open its detail pane when Play is unavailable. Play SHALL show progress until the URI is handed to the OS or the executable start request completes, and a failure SHALL show a localized error. Install SHALL open the store client on the game and SHALL be unavailable for manual entries. A game SHALL be tracked the same way whether or not it was started from GameNode; a successful process start alone SHALL not claim that it is running, which SHALL come from tracking.

#### Scenario: Play from the detail pane
- **WHEN** the user presses Play on a Steam game
- **THEN** Steam is asked to run that game and GameNode stays open

#### Scenario: Double-click or press Enter on a playable game in the library
- **WHEN** the user double-clicks a playable game tile in grid view or row in list view, or focuses it and presses Enter
- **THEN** that game is selected and launched immediately

#### Scenario: Double-click or press Enter on an unplayable game in the library
- **WHEN** the user double-clicks or presses Enter on a game whose Play action is unavailable (such as a running game or a DRM-free entry with a missing executable)
- **THEN** that game is selected and its detail pane opens showing why Play is unavailable

#### Scenario: Close the window after Play
- **WHEN** the user presses Play and then closes the GameNode window
- **THEN** the game keeps being tracked while GameNode runs in the background

#### Scenario: Unmatched manual game
- **WHEN** the user presses Play on an unmatched DRM-free game
- **THEN** its executable is started and no metadata dialog blocks play

#### Scenario: Executable fails to start
- **WHEN** Windows refuses to start the executable
- **THEN** launch progress clears with a localized error and no running state or backup is fabricated

### Requirement: Cover cache
Covers SHALL be downloaded from the image URL GameNode returns for the matched game and stored under the per-user data directory. A cached cover SHALL be shown without the network. Only HTTPS image URLs on the GameNode image host SHALL be downloaded. A failed download SHALL fall back to the placeholder and be retried on a later scan.

#### Scenario: Open the library offline
- **WHEN** the application starts without network access after covers were cached
- **THEN** the library shows the cached covers

#### Scenario: Cover URL on an unexpected host
- **WHEN** a cover URL is not HTTPS or not on the expected image host
- **THEN** it is not downloaded and the entry shows the placeholder

#### Scenario: Match changes
- **WHEN** an entry's match changes to another GameNode game
- **THEN** the new game's cover replaces the old one

### Requirement: Remembered layout
The application SHALL remember the view mode, sidebar scope, filters, sort, grouping and collapsed groups, the size of the sidebar and detail pane, and whether the detail pane and sidebar are open, and SHALL restore them on the next start. The search text SHALL NOT be remembered. A layout saved by an older build SHALL load with its provider selection turned into the equivalent store filter and its single match state, playtime and release choices turned into their new equivalents.

#### Scenario: Restart with a changed layout
- **WHEN** the user switches to list view, sets filters, sorts by playtime, groups by store, resizes the detail pane and restarts
- **THEN** the library opens in list view with the same filters, sort and grouping, and the same pane size

#### Scenario: Layout saved before filters existed
- **WHEN** a layout saved by an older build with "Installed only" on is loaded
- **THEN** it opens with the Installed availability filter on and every other filter at its default

#### Scenario: Layout saved with a provider selection
- **WHEN** a layout saved with Steam selected in the old sidebar is loaded
- **THEN** it opens on All games with Store: Steam active and the Steam store item highlighted

#### Scenario: Search is not remembered
- **WHEN** the user searches, closes the application and opens it again
- **THEN** the search box is empty and the saved filters and sort still apply

#### Scenario: Layout saved with the family filter
- **WHEN** a layout saved by an older build with the Family shared availability filter on is loaded
- **THEN** it opens with the Shared availability filter on

### Requirement: Library opens from local data
The library SHALL be shown from local data before any network request finishes. It SHALL remain usable while GameNode or Steam is unreachable. Matching, game search and Add to GameNode SHALL be disabled with an explanation until a verified session and the network are available. Cached installed, owned and family facts SHALL remain visible when a Steam request fails.

#### Scenario: Offline after a verified session
- **WHEN** GameNode becomes unreachable while the user is signed in
- **THEN** the library, covers, Play and Install keep working, and network actions say that GameNode cannot be reached

#### Scenario: Steam offline
- **WHEN** Steam cannot be reached while the cached Steam catalog exists
- **THEN** the cached Steam entries, covers, Play and Install keep working and the library shows a connection banner

#### Scenario: No cached catalog
- **WHEN** the application starts offline and Steam was never synced
- **THEN** only installed games are shown and Steam's account state explains that it could not be checked

### Requirement: Running state in the library
An entry whose game is running SHALL show a "Running" indicator in the grid, in the list and in the detail pane, and the indicator SHALL clear when the game stops. The state SHALL come from tracking, whichever way the game was started.

#### Scenario: Game started from Steam
- **WHEN** the user starts a game from Steam while the GameNode window is open
- **THEN** its entry shows Running in the current view and in the detail pane

#### Scenario: Game exits
- **WHEN** the running game's last process exits
- **THEN** the Running indicator disappears from its entry

#### Scenario: Tracking unavailable
- **WHEN** tracking is unavailable on this platform
- **THEN** no entry shows Running and nothing indicates an error

### Requirement: Visible playtime
Each installed game SHALL show its selected source's playtime in the grid, list and
detail pane. Details SHALL identify the source. Internal totals SHALL include the
current session and refresh while running. Missing store data SHALL appear as unknown,
not zero. Account changes SHALL clear old display values before loading the new account.

#### Scenario: Imported Steam total
- **WHEN** Steam records 754 minutes for a game and Store is selected
- **THEN** grid, list and details show 12 h 34 min, and details identify Steam

#### Scenario: Internal source and active session
- **WHEN** Internal is selected and a game is running
- **THEN** the view shows internal history plus elapsed session time without adding store totals

#### Scenario: Counter unavailable
- **WHEN** a store counter has not supplied a total for a game
- **THEN** the view shows an unavailable value rather than a fabricated zero

### Requirement: DRM-free details expose protection and maintenance
A DRM-free game's detail pane and context menu SHALL expose applicable launch editing, Locate executable, Remove, matching and save-protection actions. Details SHALL show the automatic-match provenance, tracking configuration and save-protection status. Controls SHALL be keyboard accessible and all user-facing strings SHALL be available in English and Brazilian Portuguese.

#### Scenario: Known game with saves
- **WHEN** a supported DRM-free game is selected
- **THEN** details show its backup status and history alongside Play and Change match

#### Scenario: Unsupported backup
- **WHEN** the selected game has no known save profile
- **THEN** details explain the missing support and offer save-location setup while Play remains available

### Requirement: Automatic watched-folder discovery and library notice
Recognized DRM-free installations found in watched folders SHALL be added to the library automatically with a preferred launch executable and matched in the background. When watched-folder scans add new entries, the library view SHALL show a dismissible notice banner identifying the newly added games. Removing a DRM-free entry SHALL suppress automatic re-addition until ignored discoveries are reset in Settings.

#### Scenario: New game discovered in a watched folder
- **WHEN** a watched folder scan finds a recognized DRM-free installation that is not already registered or ignored
- **THEN** the installation is automatically added to the library, background GameNode matching and save-profile resolution begin, and a notice banner appears in the library view

#### Scenario: Discovered folder has multiple executables
- **WHEN** a recognized installation in a watched folder contains both 32-bit and 64-bit game executables
- **THEN** discovery selects the preferred executable automatically so the entry is added immediately without blocking on a manual Settings checklist

#### Scenario: Removed game is not re-added on rescan
- **WHEN** the user removes a DRM-free entry from the library and the watched folder is rescanned
- **THEN** the removed installation is not re-added until the user resets ignored discoveries in Settings or adds its executable manually

### Requirement: Switching among detected launch executables
When a DRM-free installation folder contains multiple candidate game executables, the game settings dialog SHALL list those detected executables and allow the user to select any of them as the launch target with one action.

#### Scenario: Switch executable from Game settings
- **WHEN** a DRM-free game with multiple detected executables in its folder is opened in Game settings
- **THEN** the dialog lists the detected executables and choosing one updates the executable field

### Requirement: Per-game local save protection dialog
Opening local save protection for a DRM-free game SHALL automatically load its backup history and display the active save profile title, the exact save folders, files, and registry keys being backed up, and the backup destination folder. Snapshots SHALL display human-readable sizes and offer a restore preview showing the targets to be replaced before confirmation.

#### Scenario: View configured save protection and folders
- **WHEN** the user opens Local save protection for a DRM-free game with a resolved save profile
- **THEN** the modal displays the profile name, the resolved save file or folder paths and registry keys to be backed up, the backup archive destination, and automatically loads existing backup snapshots

#### Scenario: Preview and confirm restore
- **WHEN** the user selects a backup snapshot to restore
- **THEN** the modal shows the target paths and registry keys that will be replaced after creating a recovery backup, and offers Cancel and Confirm restore

### Requirement: All known Steam games are visible
The library SHALL show one entry per Steam app that is installed on this PC, owned by the connected Steam account, or shared with it through Steam Family. It SHALL include uninstalled and unplayed games, SHALL NOT show the same app twice, and SHALL keep saved matches and covers when the account reconnects.

#### Scenario: Owned and installed library
- **WHEN** the account owns 320 games and 18 of them are installed
- **THEN** the library shows 320 Steam entries and 18 of them are marked installed

#### Scenario: Family-shared games
- **WHEN** the account has access to games through Steam Family that it does not own
- **THEN** those games appear as Steam entries marked as family-shared

#### Scenario: Same app in two facts
- **WHEN** an app is both owned and installed, or both owned and family-shared
- **THEN** it appears once with the strongest ownership fact and the installed fact

#### Scenario: Reconnect
- **WHEN** the user signs in to Steam again after signing out
- **THEN** the previous entries return with their saved matches and covers

### Requirement: Installed filter
The library SHALL offer an Installed scope in the sidebar and an "Installed on this PC" availability option in the filter popover, both showing only entries installed on this PC. They SHALL compose with the store filter and the search text, SHALL be keyboard accessible, and SHALL be persisted as part of the library layout.

#### Scenario: Turn the filter on
- **WHEN** the user selects Installed in the sidebar
- **THEN** the view shows only installed entries and Installed is highlighted

#### Scenario: Provider and filter together
- **WHEN** Store: Steam is active and Installed on this PC is checked
- **THEN** only installed Steam entries are shown

#### Scenario: Counts follow the filter
- **WHEN** the Installed availability option changes
- **THEN** the scope and store counts show the number of entries visible under the new filter

#### Scenario: Nothing installed
- **WHEN** the filter hides every entry but the library has owned games
- **THEN** the view says that nothing is installed and offers to show all games

#### Scenario: Restart
- **WHEN** the user restarts with the Installed scope selected
- **THEN** the library opens with the same scope active

### Requirement: Ownership indicators
The grid, list and detail pane SHALL indicate whether an entry is installed on this PC and whether it is shared through its provider's declared shared access. A shared indicator SHALL name the provider's declared label. Indicators SHALL use an icon or text and SHALL NOT rely on color alone. A shared game that is also owned SHALL NOT be labelled as shared.

#### Scenario: Installed game in the full library
- **WHEN** an installed Steam game is shown while "Installed only" is off
- **THEN** its tile or row shows an installed indicator

#### Scenario: Family-shared game
- **WHEN** a shared Steam game is shown or selected
- **THEN** the grid or list and the detail pane identify it as shared through `Steam Family`

#### Scenario: Owned and shared
- **WHEN** a game is both owned and shared through Steam Family
- **THEN** it is presented as owned and not as shared

#### Scenario: Translated indicator text
- **WHEN** the application language is Brazilian Portuguese and a shared Steam game is shown
- **THEN** the surrounding indicator text is translated and the label `Steam Family` is shown unchanged

### Requirement: Owned-only Steam actions
A Steam entry that is owned or family-shared but not installed SHALL keep Play and Install through the provider's declared URIs. Play SHALL ask Steam to run the game, Install SHALL open Steam at the game, and the application SHALL NOT write to the game folder.

#### Scenario: Play an owned game that is not installed
- **WHEN** the user chooses Play on an owned Steam game that is not installed
- **THEN** Steam is asked to run that app and the application stays open

#### Scenario: Install an owned game
- **WHEN** the user chooses Install on an owned Steam game that is not installed
- **THEN** Steam opens at that app and the application does not install files itself

#### Scenario: Store client unavailable
- **WHEN** the OS has no Steam handler
- **THEN** Play and Install show a localized error and the library is unchanged

### Requirement: Steam account attention in the library
When a store account needs re-authentication or cannot be reached, or GameNode is offline, the library SHALL show a banner in the matching tone explaining that the saved library is shown, with an action: Sign in again (opens Settings > Stores), Try now (retries the sync), or none when offline. The affected store SHALL show an attention icon in the sidebar and its state in the status bar. Banners SHALL NOT block Play, Install, search, sort or selection, and SHALL be dismissible for the session.

#### Scenario: Expired session
- **WHEN** Steam rejects the stored session
- **THEN** the library keeps the cached Steam entries, shows a warning banner to sign in again, and the Steam sidebar item shows an attention icon

#### Scenario: Steam unreachable
- **WHEN** Steam cannot be reached during a sync
- **THEN** the library keeps the cached Steam entries and shows a connection banner with Try now

#### Scenario: Action opens Stores
- **WHEN** the user activates Sign in again
- **THEN** Settings opens on the Stores topic with that store's account card visible

#### Scenario: Recovered
- **WHEN** the session is restored or a later sync succeeds
- **THEN** the banner and attention icon disappear without reloading the library

#### Scenario: Dismissed
- **WHEN** the user dismisses a banner
- **THEN** it stays hidden until the application restarts or the same problem appears again after recovering

### Requirement: Catalog updates preserve the view
When a catalog sync adds or removes entries, the library SHALL keep the current provider filter, search, sort, and selection of entries that still exist. It SHALL NOT duplicate rows or jump back to the top of the view.

#### Scenario: Sync adds games
- **WHEN** a sync adds owned games while the user is browsing
- **THEN** the current view stays in place and the new entries join it under the active filter and sort

#### Scenario: Sync removes games
- **WHEN** a sync removes a game that is not selected
- **THEN** the remaining entries keep their selection and the view does not jump to the top

### Requirement: Uninstalled Steam games leave only the installed view
An entry that a completed installed scan no longer finds SHALL lose its installed fact. It SHALL leave the Installed view and SHALL remain visible if it is owned or family-shared. An entry with no remaining fact SHALL become invisible while keeping its match and cover. A failed scan SHALL keep its previous installed entries. Manual registrations SHALL remain visible as unavailable until repaired or removed, preserving matches, playtime and backup history.

#### Scenario: Uninstalled but owned
- **WHEN** an owned Steam game is uninstalled and the library rescans
- **THEN** the game leaves the Installed view and remains in the full library as owned

#### Scenario: Uninstalled and not owned
- **WHEN** an installed Steam game with no ownership fact is uninstalled and the library rescans
- **THEN** it becomes invisible and keeps its match and cover

#### Scenario: Game reinstalled
- **WHEN** a previously matched game is installed again and the library rescans
- **THEN** it reappears as installed with its previous match and cover

#### Scenario: Scan fails for one provider
- **WHEN** a provider's roots cannot be read during a scan
- **THEN** that provider's installed entries from the last successful scan remain, and the library shows that its scan failed

#### Scenario: Manual executable missing
- **WHEN** a manually registered executable is unavailable during a scan
- **THEN** its entry stays visible, Play explains why it is unavailable, and Locate executable is offered

### Requirement: Execution badge in list rows and grid cards

A list row or grid card whose entry reports execution SHALL show a compact badge: `Native` plus
the runtime and version when known for a native entry, or the Proton tool's proper name (or
`Proton` when unknown). A Proton entry with a native build SHALL add a `Native build available`
hint in its list row's flag line. The badge SHALL carry the full fact in its accessible label and
tooltip, keep installed, running, shared, favorite and hidden indicators visible, and not appear
without facts.

#### Scenario: Native entry
- **WHEN** a Steam row reports native execution in a Steam Linux Runtime
- **THEN** its badge names the runtime and version next to `Native`, such as `Native - sniper 3.0`

#### Scenario: Runtime name unavailable
- **WHEN** the native runtime's codename or version cannot be resolved
- **THEN** the badge falls back to the runtime's proper name and keeps `Native`

#### Scenario: Grid card
- **WHEN** the library is shown as a grid
- **THEN** every cover with execution facts carries the same badge and its title stays visible below the cover

#### Scenario: Proton entry
- **WHEN** a Steam row reports Proton execution with the tool name `Proton 9.0`
- **THEN** its badge reads `Proton 9.0`

#### Scenario: Custom tool name
- **WHEN** the resolved tool is a custom build such as `GE-Proton9-25`
- **THEN** the badge shows that name instead of a generic `Proton`

#### Scenario: Native build available
- **WHEN** an installed Proton entry also publishes a native Linux build
- **THEN** its list row adds a `Native build available` hint in the same flag line as the badge

#### Scenario: No execution facts
- **WHEN** an entry has no execution facts
- **THEN** the row and any grid card show no badge and their other indicators are unchanged

#### Scenario: Long tool name
- **WHEN** the tool or runtime name is longer than the badge can show
- **THEN** the badge truncates and the full text stays available to assistive technology and on hover

### Requirement: Execution filter facet

When at least one loaded entry reports execution, the filter popover SHALL offer an Execution
facet with `Native` and `Proton` and, when some entries lack facts, `Unknown`. Several choices
SHALL be alternatives inside the facet, the facet SHALL intersect the other facets, each option
SHALL show its faceted count, and the choice SHALL produce an active-filter chip and persist in
the layout and saved views. Without any reported execution the facet SHALL NOT be offered.

#### Scenario: Show only native games
- **WHEN** the user selects `Native` in the Execution facet
- **THEN** only entries that run natively are shown

#### Scenario: Combine with store and search
- **WHEN** Store: Steam, Installed and `Proton` are active and the user searches a title
- **THEN** only installed Steam Proton entries whose title matches are shown

#### Scenario: Faceted counts
- **WHEN** Store: Steam is active and the user looks at the Execution facet
- **THEN** each option shows how many entries it would leave with the other active facets applied

#### Scenario: Entries without facts
- **WHEN** some entries from a provider that reports execution lack facts, while other providers never report it
- **THEN** `Unknown` is offered and selects only the entries from the reporting provider that lack facts

#### Scenario: No execution data
- **WHEN** no loaded entry reports execution, such as a Windows or non-Steam library
- **THEN** the facet is not offered and no filter is written

#### Scenario: Remembered choice
- **WHEN** the user applies the facet, saves a view and restarts
- **THEN** the saved view and the remembered layout restore the same Execution choice

#### Scenario: Clear one facet
- **WHEN** the user removes the Execution chip
- **THEN** only that facet is cleared and the rows update

### Requirement: Execution section in the detail pane

The detail pane SHALL show an Execution section when the entry reports execution. It SHALL name
the mode, the tool or Linux runtime, and SHALL state whether the other build exists when known: a
native Linux build for a Proton entry, or a Windows build, so it can be tried through Proton, for
a native entry. It SHALL omit a fact it does not know, SHALL show no Execution section for an
entry without facts, and SHALL NOT write to the store.

#### Scenario: Native entry
- **WHEN** a native Steam game is selected
- **THEN** the section reads `Native` with its Steam Linux Runtime and, when a Windows build exists, says the game can also run through Proton

#### Scenario: Proton entry with a native build
- **WHEN** a Steam game runs through Proton and publishes a native Linux build
- **THEN** the section reads `Proton` with its tool name and says a native Linux build is available

#### Scenario: No facts
- **WHEN** a Steam entry has no execution facts while the Execution facet is offered
- **THEN** the pane shows no Execution section and no guessed mode, and the entry is found under Unknown in the facet

### Requirement: Open in Steam from the execution section

When the entry's provider declares a details action, the Execution section SHALL offer an action
that opens it, so the user can change the choice in the provider's own client. The action SHALL be
unavailable with a localized reason when the template cannot be filled or the OS has no handler,
and it SHALL NOT change Play or Install.

#### Scenario: Open the game in the store client
- **WHEN** the user chooses the details action on a Steam entry
- **THEN** the OS opens the game's page in Steam and GameNode writes nothing

#### Scenario: Unavailable action
- **WHEN** the details URI cannot be filled or no handler is registered
- **THEN** the action is disabled or reports a localized error and the library is unchanged

### Requirement: Running title names the game

The status bar, tray tooltip and notifications SHALL name a running game entry, never a Steam
runtime or Proton tool entry. When several games run, the existing deterministic order chooses
one; a tool entry SHALL never be selected while a game is running.

#### Scenario: A Proton game is running
- **WHEN** the status bar or tray shows the running game while Proton hosts it
- **THEN** the name is the game, not the Proton tool

#### Scenario: A native game is running
- **WHEN** a native game runs inside Steam Linux Runtime
- **THEN** the name is the game, not the runtime

#### Scenario: Two games are running
- **WHEN** two game entries are running at once
- **THEN** the existing deterministic first-entry order selects one game and never a tool

### Requirement: Sidebar scopes and store shortcuts
The sidebar SHALL offer the scopes All games, Installed, Favorites, Recently played (played in the last 14 days) and Running, each with its count, and one item per store that sets the Store filter to that store alone. A store item SHALL be highlighted only when the Store filter holds exactly that store. The header title SHALL name the active scope, store, collection or saved view.

#### Scenario: Recently played
- **WHEN** the user selects Recently played
- **THEN** only entries last played in the last 14 days are shown in the current sort, and the header says Recently played

#### Scenario: Store shortcut
- **WHEN** the user selects Epic under Stores
- **THEN** the scope becomes All games, the Store filter is Epic, a Store: Epic chip appears and Epic is highlighted

#### Scenario: Store counts ignore the store facet
- **WHEN** Store: Steam is active
- **THEN** the Epic sidebar count still shows how many Epic entries the other facets leave

### Requirement: Collection scopes
When the account library is available, Collections and views SHALL list the user's GameNode collections with the number of local entries in each. Selecting one SHALL show the local entries whose GameNode entry is in that collection, with the other filters applied.

#### Scenario: Select a collection
- **WHEN** the user selects the collection "Backlog curto"
- **THEN** only local entries in that GameNode collection are shown and the header title is "Backlog curto"

#### Scenario: No account library yet
- **WHEN** the account library has never been read
- **THEN** no collection items are listed and saved views still are

### Requirement: Batch bar for multi-selection
While two or more entries are selected, a floating bar SHALL show the count and offer Add to GameNode, Change status, Favorite, Match and Clear. Actions that do not apply to any selected entry SHALL be disabled with a reason. Match SHALL open the match dialog for each selected unmatched or ambiguous entry in turn.

#### Scenario: Batch bar
- **WHEN** the user selects three games
- **THEN** the bar shows "3 games selected" with its actions, above the bottom of the list

#### Scenario: Match several
- **WHEN** two unmatched games are selected and the user chooses Match
- **THEN** the match dialog opens for the first, then the second after it is confirmed or skipped

### Requirement: Multi-selection detail panel
With several entries selected, the detail pane SHALL show a stacked cover preview, the count with installed and store summaries, total playtime across stores, how many are in the GameNode library, the batch actions, and the selected entries with a way to remove each from the selection.

#### Scenario: Three selected
- **WHEN** three games are selected, two of them in the GameNode library
- **THEN** the pane says "3 games selected", shows "2 of 3" on GameNode with "1 not on GameNode", and lists the three titles

#### Scenario: Remove from selection
- **WHEN** the user removes one title from the pane's selection list
- **THEN** it is deselected and the pane updates

### Requirement: Discovered games entry
The sidebar SHALL show Discovered games with the number of discovered DRM-free candidates awaiting review, when there are any. Selecting it SHALL open the discovery review. The discovered-games banner SHALL offer the same review.

#### Scenario: Pending discoveries
- **WHEN** watched folders found three candidates that need review
- **THEN** the sidebar shows Discovered games with 3 and selecting it opens the review

### Requirement: Cover size preference
The grid view SHALL offer three cover sizes, Small, Medium (the default) and Large, chosen with the "Cover size" preference in Settings. The choice SHALL change how many covers fit per row without changing the cover aspect ratio, the entries, the filter, the sort or the selection, and SHALL be remembered with the layout. The list view SHALL NOT change.

#### Scenario: Choose large covers
- **WHEN** the user chooses Large in Settings while the grid is open behind the modal
- **THEN** the grid shows fewer, larger covers per row with the same entries and selection, and still shows Large after a restart

#### Scenario: Layout from an older build
- **WHEN** a layout saved before cover sizes existed is loaded
- **THEN** the grid uses Medium

### Requirement: Default view in Settings
The "Default view" control in Settings SHALL show and change the same remembered view mode as the library's grid/list switch. Changing either SHALL update the other.

#### Scenario: Switch from Settings
- **WHEN** the library is in grid view and the user chooses List in Settings
- **THEN** the library switches to list view and the toolbar switch shows List

### Requirement: Library opens in a chosen scope
The "Open in" preference SHALL choose the sidebar scope the library opens with at start: Last view (the default, the remembered scope), All games, Installed, Favorites or Recent. A fixed choice SHALL apply only at start and SHALL NOT stop the user from changing the scope afterwards; the remembered filters, sort and view still apply.

#### Scenario: Always open in Installed
- **WHEN** "Open in" is Installed and the user closes the application while viewing Favorites
- **THEN** the next start opens the library in Installed with the remembered view, filters and sort

#### Scenario: Last view
- **WHEN** "Open in" is Last view and the user closes the application while viewing a collection
- **THEN** the next start opens that collection

#### Scenario: Remembered scope no longer exists
- **WHEN** "Open in" is Last view and the remembered collection was deleted
- **THEN** the library opens in All games

### Requirement: Shared games can be left out per store
For each store that declares shared access, the "Include shared games" preference SHALL control whether entries that are only shared with the user (not owned and not installed) appear in the library. It SHALL be on by default. While off, those entries SHALL be left out of every scope, filter, group, count and search, while the shared catalog keeps syncing, owned and installed entries stay, and turning it back on restores them without a new sync.

#### Scenario: Leave out family-shared games
- **WHEN** the user turns "Include family-shared games" off for Steam with 11 shared-only entries
- **THEN** those 11 entries disappear from the library and its counts, the Steam card in Settings keeps showing the shared count, and owned Steam games remain

#### Scenario: Shared game is installed
- **WHEN** the preference is off and a shared-only Steam game is installed
- **THEN** that game appears in the library as installed with its shared indicator

#### Scenario: Turn it back on
- **WHEN** the user turns the preference on again
- **THEN** the shared-only entries reappear immediately with their shared indicators
