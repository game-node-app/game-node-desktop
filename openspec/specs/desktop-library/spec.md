# desktop-library Specification

## Purpose

Keep one local library of the games installed on this PC, from every loaded provider, and let the user browse, select and act on them in a native desktop view that opens from local data.

## Requirements

### Requirement: Library entries are keyed by provider
Each detected game SHALL be one library entry with the key `<provider>:<id>`. The same game found by two providers SHALL be two entries. A later scan SHALL update an entry with the same key and SHALL NOT duplicate it.

#### Scenario: One game from two providers
- **WHEN** two providers detect the same game
- **THEN** the library has one entry for each provider, with the key `<provider>:<id>`

#### Scenario: Later scan
- **WHEN** a scan finds a game with the key of an existing entry
- **THEN** the entry is updated and there is no second entry

### Requirement: Combine duplicate games across stores
While "Combine duplicate games" is enabled (the default) and the library is not grouped by Store, entries that match the same GameNode `game_id` SHALL combine into one row in library lists, counts, and Home recommendations. The winning copy SHALL follow the priority order: running, user-preferred copy for that `game_id`, installed, owned over shared-only, higher playtime, then deterministic provider and key order. Sidebar store counts SHALL remain per-store. When a game has two or more non-hidden copies, grid tiles and list rows SHALL indicate the extra copies (`+N`) and the detail pane SHALL offer a store/platform switcher that selects the chosen copy and remembers it as the preferred copy for that `game_id`.

#### Scenario: Same game on Steam and Epic
- **WHEN** a user owns the same matched game installed on Steam and owned-only on Epic with duplicate combining on
- **THEN** All games shows one row using the installed Steam copy with a `+1` indicator, sidebar counts include both Steam and Epic, and the detail pane offers switching between Steam and Epic

#### Scenario: Switch preferred copy in the detail pane
- **WHEN** the user clicks Epic in the detail pane copy switcher
- **THEN** the detail pane switches to the Epic copy, persists Epic as the preferred copy for that `game_id`, and clears any store filter that would hide it

#### Scenario: Group by store or disable combining
- **WHEN** the user groups by Store or turns off "Combine duplicate games" in the Group menu or Settings
- **THEN** every copy appears as its own row while the detail pane still offers the copy switcher

#### Scenario: Rescan an unchanged PC
- **WHEN** a scan finds the same installed games as the previous one
- **THEN** the library shows the same entries, with their matches and covers kept

#### Scenario: Game moved to another library folder
- **WHEN** a Steam game's install folder changes between scans
- **THEN** its entry keeps its key, match and cover, and shows the new folder

### Requirement: Scans run when a library opens and on demand
The application SHALL scan all loaded providers when a library finishes loading, of an account or of a guest, when the user asks for a rescan, and every 30 minutes while the library is open. Scans SHALL
run outside the interface thread, one at a time. A request made during a scan SHALL cause exactly one
more scan after it.

#### Scenario: Rescan on demand
- **WHEN** the user chooses Rescan from the library header, the app menu, the command palette or `F5`
- **THEN** a scan runs while the library stays usable, and new or removed games appear when it ends

#### Scenario: Repeated requests
- **WHEN** several rescans are requested while a scan is running
- **THEN** at most one further scan runs after the current one

#### Scenario: Game installed while the application is in the background
- **WHEN** the user installs a Steam game while the application runs with its window closed
- **THEN** the game is in the library and tracked after the next periodic scan

### Requirement: A scan shows its progress
The top bar SHALL show that a scan is running. Its state SHALL open a panel that tells, for each provider
and for the DRM-free folders, whether it is waiting, scanning, done or failed and how many games it has
found so far. A scan SHALL NOT move or replace the content of a page that has games. A library with no
game yet SHALL show the scan in the page.

#### Scenario: Scanning progress
- **WHEN** a scan is running with Steam done, Epic scanning and DRM-free folders waiting
- **THEN** the panel of the top bar shows each source with its state and its found count

#### Scenario: Games stay in place
- **WHEN** a scan starts or ends while the library shows games, or a filter that matches none
- **THEN** the search, the games and the no-match message keep their place

#### Scenario: First scan
- **WHEN** a scan is running and the library has no game
- **THEN** the page shows each source with its state and its found count

#### Scenario: Store that failed
- **WHEN** a store's scan fails
- **THEN** the panel names that store with a failure and the other stores keep their progress

### Requirement: Grid and list views
The library page SHALL show the library as a cover grid or a list, which the user switches
with the segmented control or `Ctrl+L`. Both views SHALL draw only the rows inside the viewport and a
bounded overscan. A grid tile SHALL show the cover, the title and indicators for installed, running,
shared, favourite and hidden.

#### Scenario: Switch views
- **WHEN** the user switches from grid to list
- **THEN** the same entries, filter, sort, grouping and selection are shown as a virtualized list

#### Scenario: No cover available
- **WHEN** an entry is unmatched or its cover is not cached
- **THEN** it shows a placeholder with the detected title

#### Scenario: Running tile
- **WHEN** a game is running
- **THEN** its tile shows a Running badge with the session time

#### Scenario: Scroll a large library
- **WHEN** the user scrolls rapidly through hundreds of games
- **THEN** only the visible rows are drawn, covers decode outside the interface thread, and scrolling
  stays responsive with a bounded number of decoded pictures

#### Scenario: Drag the scroll bar
- **WHEN** the user drags the scroll bar through the library, with the button still down
- **THEN** the covers on the screen load first, without a wait for covers that went by, and they load
  also while the pointer rests on the bar

#### Scenario: Very large window
- **WHEN** the window is so large that it wants more covers than the renderer has places for
- **THEN** the covers on the screen load first, and new covers continue to load while the user scrolls

#### Scenario: Fractional display scale on Wayland
- **WHEN** the compositor supports fractional scaling and the display uses a scale such as 150 %
- **THEN** the window is drawn at that exact scale, also after the scale changes while the application runs

#### Scenario: A cover that cannot be read
- **WHEN** the file of a visible cover is missing or damaged
- **THEN** the tile keeps its placeholder, the cover is not read again for one minute, and the idle
  window does no more work than without that cover

### Requirement: The list shows columns that sort
The list SHALL show a selection checkbox, the cover, the title with its subtitle and flags, the
store, the GameNode status, the match, the play time and the last session, with a favourite control
on each row. Clicking a column header SHALL sort by that column and clicking it again SHALL reverse
the order.

#### Scenario: Sort from a column header
- **WHEN** the user clicks the Time header, then clicks it again
- **THEN** the rows sort by play time with the most played first, then the least played first, and the
  header marks the direction

#### Scenario: Installed and shared flags
- **WHEN** a row is installed, or shared through its store
- **THEN** its flag line says Installed or the shared label with an icon, never by colour alone

### Requirement: Filter, search and sort
The sidebar SHALL offer the scopes and the store shortcuts described under "Sidebar scopes and store
shortcuts". The toolbar SHALL offer a title search, a filter popover and one chip for each active
facet, and SHALL offer a single action that clears every filter.

#### Scenario: Filter by store and search
- **WHEN** the user selects Steam under Stores and types part of a title
- **THEN** only Steam entries whose detected or matched title contains that text are shown

#### Scenario: Combine facets
- **WHEN** the user chooses Installed, Last session: 30 days and a release decade
- **THEN** only entries that fit every active facet are shown

#### Scenario: Availability facts are alternatives
- **WHEN** Installed and Shared are both chosen
- **THEN** entries that are installed, shared, or both are shown

#### Scenario: Several stores
- **WHEN** Steam and Epic are both chosen in the Store facet
- **THEN** entries of either store are shown and no store item in the sidebar is highlighted

#### Scenario: Match-state facets
- **WHEN** the user chooses Needs review
- **THEN** only entries whose match is ambiguous are shown, and Marked as not a game stays a separate
  choice

#### Scenario: Play-history facets
- **WHEN** the user chooses History: Never played and Play time: Any
- **THEN** only entries whose source reports zero are shown, and an unknown play time is not shown as
  unplayed

#### Scenario: Release decades follow the library
- **WHEN** the library holds games of the 2000s and the 2020s only
- **THEN** the Release facet offers Any, 2020s and 2000s, and offers Before 1990 or Unknown only when
  such a game exists

### Requirement: Sort keys and directions
The user SHALL be able to sort by title, store, match state, GameNode status, release year, play
time, last played, date added, achievements, time to finish or size on disk, from the Sort menu, the
list headers, or `Shift+S` for the direction. A key SHALL start in its natural direction and only
the leading order SHALL flip.

#### Scenario: Sort by play time
- **WHEN** the user chooses Play time
- **THEN** the rows are ordered with the most played first, and entries without a value come last

#### Scenario: Sort by GameNode status
- **WHEN** the user sorts by GameNode status
- **THEN** the rows order Playing, Ongoing, Planned, Finished, Dropped, in the library without a
  status, then not on GameNode, with ties by title

#### Scenario: Natural direction
- **WHEN** the user chooses Release year, Last played, Date added, Achievements or Size on disk
- **THEN** the order starts with the newest, the most or the largest, while Title and Store start A to
  Z and Time to finish starts with the shortest

#### Scenario: Direction
- **WHEN** the user changes the sort direction
- **THEN** only the leading order flips, the control names the resulting order, and ties keep their
  order

#### Scenario: No shared access anywhere
- **WHEN** no loaded store declares shared access
- **THEN** the availability facet offers only Installed and Owned

### Requirement: The facets of the filter popover
The popover SHALL offer availability, store, shortcuts (favourites only, running only, show hidden),
match state, GameNode status, mood, time to finish, play time, history, achievements, size on disk,
last session, release, date added and, when a store reports it, execution. Store, match state,
GameNode status, execution, mood, time to finish, achievements and size on disk SHALL accept several
choices, which are alternatives inside their facet, and the facets SHALL intersect.

#### Scenario: Faceted counts
- **WHEN** Store: Steam is active and the user looks at the Match facet
- **THEN** each match option shows how many Steam entries it would leave, and the Store options show
  counts computed without the Store facet

#### Scenario: Mood and time to finish
- **WHEN** the user chooses the mood Relax and the lengths Short and Medium
- **THEN** only games of that mood with a short or a medium time to finish are shown

#### Scenario: Size on disk
- **WHEN** the user chooses more than 50 GB
- **THEN** only installed games of that size are shown, and a game whose size is not known is found
  under Unknown

#### Scenario: Search inside the popover
- **WHEN** the user types "steam" in the popover's search
- **THEN** only the options and sections whose label contains it stay visible

#### Scenario: No installed games
- **WHEN** Installed is the only fact chosen and no entry is installed
- **THEN** the view explains that nothing is installed for that store instead of showing a generic
  no-match message

### Requirement: Filter feedback and clearing
The library SHALL show how many entries the active filters and the search leave, SHALL show one
removable chip per active facet, and SHALL offer one action that clears them all. Each option of the
popover SHALL show how many entries it would leave with the other facets applied. The Filters button
SHALL show the number of active facets, and clearing the filters SHALL keep the search text.

#### Scenario: Active filters
- **WHEN** several filters are active
- **THEN** each has a chip, the Filters button shows their number, and the header shows the filtered
  count of the total

#### Scenario: Remove one filter
- **WHEN** the user removes one chip
- **THEN** only that facet is cleared and the rows update

#### Scenario: Clear all
- **WHEN** the user chooses Clear filters
- **THEN** every filter returns to its default and the search text stays

#### Scenario: Counts never promise hidden rows
- **WHEN** a filter hides most of a store's games
- **THEN** the sidebar count of that store matches the rows that the view would show for it

### Requirement: Empty library guidance
When a scan finds no game and no store is connected and no folder is watched, the library SHALL show
a first-run guide with three steps: sign in to GameNode, connect a store, add a DRM-free folder.
Each step SHALL show whether it is done and offer its action, and the guide SHALL offer Rescan.

#### Scenario: A new installation
- **WHEN** the library is empty, no store account is connected and no folder is watched
- **THEN** the library shows the first-run guide, marks the sign-in step done for a signed-in user, and
  offers Connect and Choose folder

#### Scenario: Without an account
- **WHEN** a guest sees the guide
- **THEN** the sign-in step is open and offers Sign in, and the other two steps work without it

#### Scenario: No game found but a store is connected
- **WHEN** a scan finishes with no game and a store account is already connected
- **THEN** the library says that no game was found, names the stores it looked in, and offers Rescan

#### Scenario: No installed games but other games
- **WHEN** the Installed filter is on and the library holds games that are not installed
- **THEN** the library explains that nothing is installed and offers to show all games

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
Each entry SHALL have a context menu, opened by right-click or by the keyboard menu key, grouped
into play, GameNode, organisation, tools and danger sections. It SHALL hold only the actions that
apply to that entry. Install SHALL be left out for a store without an install address, and Uninstall
in the store for a game that is not installed or whose store has no uninstall address.

#### Scenario: The actions of one game
- **WHEN** the menu opens on a matched, installed Steam game
- **THEN** it offers Play, Open install folder, Uninstall in the store, Edit on GameNode or Add to
  GameNode, Change match, the favourite action, Add to collection, Game tools, Game diary, View
  achievements and Hide from library

#### Scenario: A DRM-free game
- **WHEN** the menu opens on a DRM-free game
- **THEN** it offers Play, Game tools, Game diary, Game settings, Locate executable, Remove from
  library, Local save protection, Match or Change match and Add to GameNode, and no Install

#### Scenario: Save protection of a store game
- **WHEN** the menu opens on an installed game of a store on Windows
- **THEN** it also offers Local save protection, and for a game that is not installed it does not

#### Scenario: Several games
- **WHEN** several games are selected
- **THEN** Play, Game tools and Change match are not offered, while Add to GameNode, Change status,
  favourites, Add to collection and Hide from library are

### Requirement: Remove a game from the library
The detail pane SHALL offer Remove from library for every entry. It SHALL ask first, and SHALL let
the user choose whether the game may come back with a later scan. Removing SHALL NOT delete files of
the game, uninstall it or delete its save backups.

#### Scenario: Remove a store game for good
- **WHEN** the user removes a store game and chooses not to import it again
- **THEN** the entry leaves the library and later scans do not bring it back

#### Scenario: Remove a store game for now
- **WHEN** the user removes a store game and only wants it gone now
- **THEN** a later scan that finds the game adds it again

#### Scenario: Bring removed games back
- **WHEN** the user chooses Show hidden games in Settings › Stores
- **THEN** the removed store games are considered again

### Requirement: Detail pane
Selecting one entry SHALL show a detail pane with a hero image, the title, the store and the release
year, the primary Play or Install action, a favourite control, a menu of more actions and the state
pills. It SHALL hold stat cards for play time with its source, the last session and achievements or
saves, and sections for GameNode, Match, Achievements, this PC and Game tools.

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

#### Scenario: Store without an install address
- **WHEN** a game of a store without an install address is selected and it is not installed
- **THEN** the pane shows no Install action

#### Scenario: Diary
- **WHEN** a game is selected
- **THEN** the pane offers Game diary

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
Play SHALL open the launch address of the store's manifest, or start the approved program of a
DRM-free game or of the record of a store game, without a shell. Install SHALL open the install address of the
manifest and SHALL be unavailable for a DRM-free entry. Both SHALL show progress on the control itself,
without moving the details, until the system takes the request. A failure SHALL show a localized error.

#### Scenario: Play from the detail pane
- **WHEN** the user presses Play on a Steam game
- **THEN** Steam is asked to run that game and GameNode stays open

#### Scenario: Double-click or press Enter on a playable game in the library
- **WHEN** the user double-clicks a playable game tile in grid view or row in list view, or focuses it and presses Enter
- **THEN** that game is selected and launched immediately

#### Scenario: Double-click or press Enter on an unplayable game in the library
- **WHEN** the user double-clicks or presses Enter on a game whose Play action is unavailable (such as a running game or a DRM-free entry with a missing executable)
- **THEN** that game is selected and its detail pane opens showing why Play is unavailable

#### Scenario: Program named by a store
- **WHEN** the record of a store game names a program as its launch target
- **THEN** Play is unavailable until the user approves that program in the detail pane, and starts it
  after that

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
A cover SHALL be downloaded only from the image address that the application builds itself from the
IGDB picture of the matched game, and only while GameNode is reachable. It SHALL be kept in the
account's folder on this PC and SHALL be shown without the network after that. An address that does
not fit the expected shape SHALL NOT be requested.

#### Scenario: Open the library offline
- **WHEN** the application starts without network access after covers were cached
- **THEN** the library shows the cached covers

#### Scenario: An address of another host
- **WHEN** a reported picture address is not on the IGDB image host or is not a `.jpg`
- **THEN** it is not requested and the entry shows the placeholder

#### Scenario: A failed download
- **WHEN** a cover cannot be downloaded
- **THEN** the entry shows the placeholder and the download is tried again later

#### Scenario: Match changes
- **WHEN** an entry's match changes to another GameNode game
- **THEN** the new game's cover replaces the old one

### Requirement: Remembered layout
The application SHALL remember, for each account, the view mode, the cover size, the scope, the
filters, the sort, the grouping and the collapsed groups, the width of the sidebar and of the detail
pane, and whether each is open, and SHALL restore them at the next start. The search text SHALL NOT
be remembered. A collection or a saved view that no longer exists SHALL become All games.

#### Scenario: Restart with a changed layout
- **WHEN** the user switches to list view, sets filters, sorts by playtime, groups by store, resizes the detail pane and restarts
- **THEN** the library opens in list view with the same filters, sort and grouping, and the same pane size

#### Scenario: Search is not remembered
- **WHEN** the user searches, closes the application and opens it again
- **THEN** the search box is empty and the saved filters and sort still apply

#### Scenario: A collection that is gone
- **WHEN** the remembered scope is a collection that was deleted at GameNode
- **THEN** the library opens on All games

#### Scenario: Each account keeps its own layout
- **WHEN** another GameNode account signs in
- **THEN** the library opens with that account's own saved layout

### Requirement: Library opens from local data
The library SHALL be shown from local data before any network request finishes, and SHALL stay usable
while GameNode or a store is unreachable. While a session is not verified or the network is down,
matching and the GameNode search SHALL be unavailable, with an explanation, and changes of the GameNode library SHALL
be saved for later. Cached
installed, owned and shared facts SHALL stay visible after a failed store request.

#### Scenario: Offline after a verified session
- **WHEN** GameNode becomes unreachable while the user is signed in
- **THEN** the library, covers, Play and Install keep working, changes are saved for later, and matching and search say that GameNode cannot be reached

#### Scenario: Without an account
- **WHEN** nobody is signed in
- **THEN** the guest library opens from local data, Play, Install, matching and the GameNode search work, and Add to GameNode says that it needs an account

#### Scenario: Steam offline
- **WHEN** Steam cannot be reached while the cached Steam catalog exists
- **THEN** the cached Steam entries, covers, Play and Install keep working and the library shows a connection message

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
- **WHEN** the process listings fail
- **THEN** no entry shows Running, and the status bar says that play time is not counted now

### Requirement: Visible play time
Each game SHALL show the play time of the selected source in the grid, the list and the detail pane,
and the details SHALL name the source. An internal total SHALL include the running session. Time from
other computers of the account SHALL be added and named apart in the details. A value that the source does not have SHALL be unknown, never zero, and an account change SHALL clear the
previous values first.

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
The detail pane and the menu of a DRM-free game SHALL offer the launch editing, Locate executable,
Remove, matching and save protection that apply to it, and SHALL show the tracking configuration and
the state of the save protection. Every control SHALL work from the keyboard and every text SHALL
exist in English and Brazilian Portuguese.

#### Scenario: Known game with saves
- **WHEN** a supported DRM-free game is selected
- **THEN** details show its backup status and history alongside Play and Change match

#### Scenario: Store game with saves
- **WHEN** an installed game of a store is selected on Windows
- **THEN** its menu opens the same save protection, and launch editing and Locate executable are not
  offered

#### Scenario: Unsupported backup
- **WHEN** the selected game has no known save profile
- **THEN** details explain the missing support and offer save-location setup while Play remains available

### Requirement: Automatic watched-folder discovery and library notice
Recognized DRM-free installations found in watched folders SHALL be added to the library automatically with a preferred launch executable and matched in the background. When watched-folder scans add new entries, the library view SHALL show a dismissible message, over the lower edge of the page, that names the newly added games. Removing a DRM-free entry SHALL suppress automatic re-addition until ignored discoveries are reset in Settings.

#### Scenario: New game discovered in a watched folder
- **WHEN** a watched folder scan finds a recognized DRM-free installation that is not already registered or ignored
- **THEN** the installation is automatically added to the library, background GameNode matching and save-profile resolution begin, and a message appears in the library view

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
Opening local save protection for a DRM-free game, or for an installed store game on Windows, SHALL load its backup history and display the active save profile title, the exact save folders, files, and registry keys being backed up, and the backup destination folder. Snapshots SHALL display human-readable sizes and offer a restore preview showing the targets to be replaced before confirmation.

#### Scenario: View configured save protection and folders
- **WHEN** the user opens Local save protection for a DRM-free game with a resolved save profile
- **THEN** the modal displays the profile name, the resolved save file or folder paths and registry keys to be backed up, the backup archive destination, and automatically loads existing backup snapshots

#### Scenario: Store game without a profile yet
- **WHEN** the user opens Local save protection for a store game that has no save profile
- **THEN** the modal says that nothing is configured, and Back up now looks for the saves of the game first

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
When a store account needs re-authentication or cannot be reached, or GameNode is offline, the library SHALL show a message over the lower edge of the page, with an action: Sign in again (opens Settings > Stores), or Try now (asks again). The affected store SHALL show an attention icon in the sidebar and its state in the status bar. The message SHALL NOT move the page or block Play, Install, search, sort or selection, and SHALL be dismissible for the session.

#### Scenario: Expired session
- **WHEN** Steam rejects the stored session
- **THEN** the library keeps the cached Steam entries, shows a message to sign in again, and the Steam sidebar item shows an attention icon

#### Scenario: Steam unreachable
- **WHEN** Steam cannot be reached during a sync
- **THEN** the library keeps the cached Steam entries and shows a connection message with Try now

#### Scenario: Last games under a message
- **WHEN** a message shows and the user scrolls to the end of the library
- **THEN** the last games can be seen above the message

#### Scenario: GameNode unreachable
- **WHEN** GameNode cannot be reached and two changes wait
- **THEN** the message says that two changes are saved on this computer and offers Try now

#### Scenario: Action opens Stores
- **WHEN** the user activates Sign in again
- **THEN** Settings opens on the Stores topic with that store's account card visible

#### Scenario: Recovered
- **WHEN** the session is restored or a later sync succeeds
- **THEN** the message and attention icon disappear without reloading the library

#### Scenario: Dismissed
- **WHEN** the user dismisses a message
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
facet with `Native`, `Proton`, and — when such entries exist — `Compatibility tool` (`Compat`)
and `Unknown`. Several choices SHALL be alternatives inside the facet, the facet SHALL intersect
the other facets, each option SHALL show its faceted count, and the choice SHALL produce an
active-filter chip and persist in the layout and saved views. Without any reported execution the
facet SHALL NOT be offered.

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
the mode (`Native`, `Proton`, or `Compatibility tool`), the tool or Linux runtime, whether it is
the store default or a per-game override, the installed build version when known, any pending build
switch, and whether the other build exists when known. It SHALL omit a fact it does not know and
SHALL show no Execution section for an entry without facts. When the provider declares
`compat_tools`, the section SHALL offer a modal picker to choose an installed compatibility tool or
restore the store default; applying a change SHALL be refused while the store client or the game
is running, and SHALL rescan on success.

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

The status bar, the tray menu and the tray tooltip SHALL name a running game entry, never a Steam
runtime or Proton tool entry. When several games run, the tray SHALL name the game that started last
and the status bar SHALL name one of them; a tool entry SHALL never be named.

#### Scenario: A Proton game is running
- **WHEN** the status bar shows the running game while Proton hosts it
- **THEN** the name is the game, not the Proton tool

#### Scenario: A native game is running
- **WHEN** a native game runs inside Steam Linux Runtime
- **THEN** the name is the game, not the runtime

#### Scenario: Two games are running
- **WHEN** two games run on Windows
- **THEN** the tray menu and its tooltip name the one that started last

### Requirement: Sidebar scopes and store shortcuts
The sidebar SHALL offer Home, the scopes All games, Installed, Favorites, Recently played (the last 14 days), Running and Free up space, each with its count, and one item per store that sets the Store filter to that store alone. A store item SHALL be highlighted only when the Store filter holds exactly that store. The header title SHALL name the active scope, store, collection or saved view.

#### Scenario: Recently played
- **WHEN** the user selects Recently played
- **THEN** only entries last played in the last 14 days are shown in the current sort, and the header says Recently played

#### Scenario: Free up space
- **WHEN** the user selects Free up space
- **THEN** only installed games that do not run and were not played for 90 days, or never, are shown, the largest first
- **AND** the former sort comes back when the user leaves the scope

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
The sidebar SHALL show Discovered games with the number of discovered DRM-free candidates awaiting review, when there are any. Selecting it SHALL open the discovery review. The message about discovered games SHALL offer the same review.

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

### Requirement: The application opens in a chosen place
The "Open in" preference SHALL choose where the application opens at start: Home (the default), Last view (the remembered scope), All games, Installed, Favorites or Recent. A fixed choice SHALL apply only at start and SHALL NOT stop the user from changing the scope afterwards; the remembered filters, sort and view still apply.

#### Scenario: Default
- **WHEN** the application starts for the first time
- **THEN** it opens on Home, and the library page keeps its remembered scope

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

### Requirement: Open folder in the removal window
When the window that removes a DRM-free game offers Open folder, the button SHALL open the folder of this
game in the file manager of the system.

#### Scenario: Look at the folder before the removal
- **WHEN** the user presses Open folder in the removal window of a DRM-free game
- **THEN** the folder of the game opens, and the window stays

### Requirement: The menu key acts on the focused game
The menu key and Shift+F10 in the library SHALL open the menu of the focused game and select it when it is
not in the selection. When there is no game to show, no menu SHALL open. A menu whose games leave the view
SHALL close and give the keyboard back to the library.

#### Scenario: After Escape
- **WHEN** the user clears the selection with Escape and presses Shift+F10
- **THEN** the focused game is selected and its menu opens

#### Scenario: The game leaves the view
- **WHEN** the menu of a game is open and the game leaves the view
- **THEN** the menu closes and the shortcuts of the library work

### Requirement: Shared games are a filter only where they exist
The filter for shared games SHALL be offered only when a store of the library names shared access, when
there are shared games, or while this filter is on.

#### Scenario: No store with shared games
- **WHEN** no store names shared access and the user opens the filters
- **THEN** the availability choices hold no shared games

#### Scenario: The filter is on
- **WHEN** the filter is on and the store with shared games is turned off
- **THEN** the filter is still offered, so that the user can turn it off

### Requirement: Notices do not promise an unknown time
When a store cannot be reached, the notice SHALL say that the application tries again with the next check,
SHALL offer to try now, and SHALL NOT give a time that the application does not know.

#### Scenario: A store cannot be reached
- **WHEN** the catalogue of a store cannot be read because the store cannot be reached
- **THEN** the notice names the store, says that the games are still available, and gives no number of
  minutes

### Requirement: The removal window names the game
The window that removes a game from the library SHALL name this game, also when its row is not in the
present view. A general name SHALL be in the language of the interface.

#### Scenario: The row is not visible
- **WHEN** the window is open in Portuguese and a filter hides the row of the game
- **THEN** the title of the window still has the name of the game and no English words around it

### Requirement: A deleted collection is left
When a complete read of the account library no longer has the collection that is the active scope, the application SHALL change the scope to All games and remember it. A failed read SHALL NOT change the scope. The other filters, the search and the order SHALL stay.

#### Scenario: Collection deleted on the website
- **WHEN** a collection is open in the library, it is deleted on the website, and the next read of the account library ends
- **THEN** the library shows All games, without a restart

#### Scenario: The read fails
- **WHEN** the read of the account library fails while a collection is open
- **THEN** the collection stays open with the games known before

### Requirement: Open the prefix of a game
On Linux, the details, the actions menu and the context menu of a game SHALL offer to open the folder
of its Wine or Proton prefix. This SHALL apply to a DRM-free Windows game and to a store game whose
plugin reports a prefix. A game without a prefix SHALL NOT have this action. The application SHALL
create the folder for a DRM-free game that has none yet, and SHALL NOT create the prefix of a store.

#### Scenario: DRM-free Windows game
- **WHEN** the user opens the prefix of a DRM-free Windows game from its details or a menu
- **THEN** the file manager shows the prefix that the game uses, also when the user chose another folder

#### Scenario: Store game
- **WHEN** a store plugin reports the prefix of a game and the user opens it
- **THEN** the file manager shows that prefix

#### Scenario: Prefix of a store is gone
- **WHEN** the reported folder does not exist any more or has no `drive_c`
- **THEN** nothing opens and no folder is created

#### Scenario: No prefix
- **WHEN** the game is a native program, has no known prefix, or the application runs on Windows
- **THEN** neither the details nor the menus offer the action
