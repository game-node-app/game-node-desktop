# desktop-providers Specification

## Purpose

Describe each game source (a store plugin or manual adds) with one manifest, turn what is on disk or in the account into plain game records, and keep launch and install limited to what each manifest declares.

## Requirements

### Requirement: Every store is a plugin

Every store SHALL be a separate program in `packages/plugin_*` with a `plugin.json`, started by
the application for a job and ended after the answer. The manifest SHALL give the store's id, name,
icon, platforms, launch, install and details addresses, excluded and protected ids, image hosts,
sign-in policy, and whether it has a catalogue, a playtime counter and achievements. The engine,
the contract and the screens SHALL name no store: a new store SHALL need only its own package.

#### Scenario: Steam on a supported platform
- **WHEN** the application starts on Windows or Linux with the Steam package present
- **THEN** Steam is listed as a store without a separate installation

#### Scenario: Store for another platform
- **WHEN** a plugin's manifest names no target of the current system
- **THEN** that store is not loaded and not shown as a filter

#### Scenario: No store in the engine
- **WHEN** the engine, the contract and the screens are read
- **THEN** none of them contains a store name, address or rule

#### Scenario: Stopped store
- **WHEN** the user stops a store in Settings › Plugins
- **THEN** its scans, account actions and events stop, its saved games stay in the library, and the
  choice is kept after a restart

### Requirement: Bundled plugins and their systems

A store that comes with the application SHALL be an official plugin in the `plugins` folder beside
the program, and SHALL be loaded only where its manifest names a target. Steam SHALL name Windows
and Linux; Epic Games SHALL name Windows only; the package manager plugin SHALL name Linux only.

#### Scenario: Epic on Linux
- **WHEN** the application starts on Linux
- **THEN** Epic Games is not loaded, not listed as a store and not available for an account

#### Scenario: Epic on Windows
- **WHEN** the application starts on Windows with the Epic package present
- **THEN** Epic Games is listed as a store with an account, installed games and play time


### Requirement: Scanners return plain records
Each scan SHALL produce records with a provider-local `id`, an optional `name`, an `install_dir`
that may be empty, and further named text fields. Every store SHALL produce the same shape, so the
engine treats them alike. A record without a usable `id` SHALL be dropped and logged, and an `id`
that repeats within one answer SHALL be kept once.

#### Scenario: Scanner output
- **WHEN** the Steam scanner reads an installed game
- **THEN** the engine receives a record with that game's app id, name and install folder

#### Scenario: Incomplete record
- **WHEN** a scanner encounters a game entry with no usable id
- **THEN** that entry is left out of the library and the rest of the scan continues

#### Scenario: Record without a folder
- **WHEN** a provider reports a game that is not installed on this PC
- **THEN** the record is kept with an empty install folder and the entry is not shown as installed

### Requirement: Placeholder filling
The application SHALL fill a store's `{id}` in its launch, install and details addresses from the
record's id. An id that holds anything other than letters, digits, `-`, `_` and `.`, or that is
longer than 200 characters, SHALL NOT produce an address. An address template with no usable value
SHALL leave its action unavailable.

#### Scenario: Fill a launch address
- **WHEN** a Steam record with id `620` is launched with `steam://rungameid/{id}`
- **THEN** the target is `steam://rungameid/620`

#### Scenario: Value with reserved characters
- **WHEN** a record id contains `/`, `?`, `#`, `%`, whitespace or control characters
- **THEN** the action is unavailable and nothing is opened

#### Scenario: Missing id
- **WHEN** the record has no id for the address
- **THEN** the action is unavailable for that game and nothing is opened

### Requirement: Approved URI and executable game launch
Play, Install and Details SHALL open only the addressed URI of the store's own manifest, passed as
one argument without a shell. The DRM-free provider SHALL additionally permit Play through a
user-approved executable inside its registered game folder, with a stored argument list and working
directory. DRM-free entries SHALL have no Install action. Executable targets SHALL be revalidated
before each launch.


#### Scenario: Play a Steam game
- **WHEN** the user plays a detected Steam game
- **THEN** the OS opens `steam://rungameid/<id>` with the registered Steam handler

#### Scenario: Install through the store client
- **WHEN** the user chooses Install for a Steam game
- **THEN** the OS opens `steam://nav/games/details/<id>` and the application writes nothing to game folders

#### Scenario: Handler is missing
- **WHEN** the OS has no handler for the scheme or opening fails
- **THEN** the application shows a localized error naming the store and the library is unchanged

#### Scenario: Direct executable launch
- **WHEN** the user plays an available DRM-free entry
- **THEN** its approved executable is started with its stored argument list and working directory without invoking a shell

#### Scenario: Escaping the registered folder
- **WHEN** an executable resolves through a replaced junction outside its registered game folder
- **THEN** launch is refused and the entry offers repair

### Requirement: Store roots come from the manifest
A store's manifest SHALL name the places to look for it, for each system: a path with `~` or a
`%NAME%` of the system, or a value of the Windows registry. The application SHALL fill the real
places into the context of the plugin, which decides how to read them. A missing place SHALL NOT be
an error, and places that resolve to the same folder SHALL be given once.

#### Scenario: Native and Flatpak Steam on one Linux PC
- **WHEN** both native and Flatpak Steam are installed with different games
- **THEN** games from both appear in the library

#### Scenario: Symlinked native root
- **WHEN** `~/.steam/steam` is a link to `~/.local/share/Steam`
- **THEN** each game appears once

#### Scenario: Steam not installed
- **WHEN** no Steam place exists
- **THEN** the scan finishes with no Steam games and no error message

#### Scenario: Registry place of Epic
- **WHEN** the Epic plugin runs on Windows
- **THEN** its manifest names the registry value and the ProgramData folder where the launcher keeps
  its games

### Requirement: Steam roots
The Steam provider SHALL look at the Windows registry value `HKCU\Software\Valve\Steam\SteamPath`,
and on Linux at `~/.steam/steam`, `~/.local/share/Steam` and Flatpak Steam's data folder, as its
manifest names them.

#### Scenario: Only the manifest says where
- **WHEN** the Steam manifest is read
- **THEN** those places are in its `provider.roots` and no other part of the application names them

### Requirement: Steam library scanning
The Steam scanner SHALL read every library folder that `libraryfolders.vdf` lists and each
`appmanifest_*.acf` in it. A game SHALL be included when its app manifest has a numeric app id and
its install folder exists. Steam runtimes, Proton builds and redistributables SHALL NOT appear, from
the manifest's excluded ids and from the app type in Steam's own app info.


#### Scenario: Games across several library folders
- **WHEN** Steam has games in its main folder and on a second drive
- **THEN** games from every listed folder appear with their install folders

#### Scenario: Unreadable or malformed file
- **WHEN** a library folder is offline or one app manifest is malformed
- **THEN** that folder or game is skipped and logged, and the other games still appear

#### Scenario: Steam tools are hidden
- **WHEN** Steam Linux Runtime, Proton or Steamworks Common Redistributables are installed
- **THEN** they are not shown as games

### Requirement: Store playtime counter
A store's manifest SHALL state whether it has a playtime counter and the name that GameNode knows
the store by for play time. With Store selected, a store with a counter SHALL use it. With Internal
selected, or without a counter, measured sessions SHALL be used. A counter that cannot read a
game's total SHALL leave that game's total unchanged, not set it to zero.

#### Scenario: Provider without a counter
- **WHEN** a store has no counter
- **THEN** its games' play is recorded as measured sessions

#### Scenario: Counter cannot read a game
- **WHEN** the counter's file is missing, unreadable or has no entry for a game
- **THEN** no total is submitted for that game and the failure is logged without file contents


### Requirement: Steam playtime counter
The Steam integration SHALL read each Steam account's per-game total and last-played time from that account's `localconfig.vdf` under every discovered Steam root when its counter is requested. A game's total SHALL come from the Steam account that played it most recently. Fields SHALL follow `docs/steam-playtime-counter.md`: Playtime minutes converted to seconds and LastPlayed Unix seconds. Core SHALL retain attribution and submission policy.

#### Scenario: One Steam account
- **WHEN** one Steam account on the PC has 754 minutes recorded for app `620`
- **THEN** the total for `steam:620` is 45240 seconds, with that account's last-played time

#### Scenario: Two Steam accounts played the same game
- **WHEN** two Steam accounts on the PC have totals for app `620`
- **THEN** the total from the account with the later last-played time is used

#### Scenario: Malformed config
- **WHEN** one account's `localconfig.vdf` is malformed
- **THEN** that account is skipped and logged, and the other accounts' totals are still read

### Requirement: The DRM-free provider is part of the application
The application SHALL have one provider of its own, not a plugin: id `manual`, display name
DRM-free, playtime source `manual`. On Windows its scan SHALL read approved local registrations;
on other systems it SHALL list nothing. Its ids SHALL be installation identities rather than
catalog or save-manifest ids. Unapproved folder discoveries SHALL never be scanner records. It
SHALL not declare a store counter, an install action or an account.

#### Scenario: Scan manual registrations
- **WHEN** a scan runs after an executable was manually added
- **THEN** its `manual:<installation id>` entry appears alongside Steam entries without requiring another picker interaction

#### Scenario: GameNode identity changes
- **WHEN** the GameNode match or Ludusavi profile changes
- **THEN** the provider id, installation id and `manual` playtime source stay unchanged

#### Scenario: DRM-free outside Windows
- **WHEN** the application runs on Linux
- **THEN** the DRM-free provider lists no games and Settings shows its panel as unavailable

### Requirement: Store catalog capability
A store's manifest SHALL state whether the store has a catalogue, by the `library.catalog`
permission. A store without it SHALL have no account connection or owned-library import. Catalog
records SHALL carry a store-local id and a name; the manifest's `exclude_ids` SHALL apply to them.

#### Scenario: Steam declares a catalog
- **WHEN** the Steam manifest has the `library.catalog` permission
- **THEN** Steam can list owned and family-shared games in addition to installed games

#### Scenario: Empty catalog record
- **WHEN** a catalog response contains an entry without a usable id or without a name
- **THEN** that entry is dropped and logged and the rest of the catalog is kept

#### Scenario: Excluded app
- **WHEN** an owned or family-shared app id appears in the manifest's `exclude_ids`
- **THEN** it does not become a library entry

### Requirement: Steam owned catalog
With a valid Steam session, the Steam catalog SHALL read every game the account owns, including uninstalled, unplayed, and free games, using the account's short-lived web API token. It SHALL keep numeric app ids with non-empty names, remove duplicates, and treat an empty library as a successful empty catalog. Transient Steam responses SHALL be retried a bounded number of times.

#### Scenario: Full owned library
- **WHEN** the account owns 320 games and only 18 are installed
- **THEN** the catalog yields all 320 app ids and names, and the 18 installed entries keep their install folders

#### Scenario: Empty library
- **WHEN** Steam successfully reports that the account owns no games
- **THEN** the owned catalog is empty and no error is shown

#### Scenario: Transient failure
- **WHEN** Steam answers with a rate limit or a server error
- **THEN** the request is retried a bounded number of times and then reported as a temporary failure

#### Scenario: Authentication rejected
- **WHEN** Steam rejects the web API token
- **THEN** the catalog reports an authentication rejection and the account becomes expired

### Requirement: Steam Family shared catalog
When the account belongs to a Steam Family, the catalog SHALL read the games shared with it and treat them as visible Steam entries distinct from owned games. An account in no family SHALL produce no family-shared games without an error. A family-shared game that the account also owns SHALL be treated as owned only.

#### Scenario: Family games
- **WHEN** the account belongs to a family that shares games it does not own
- **THEN** those games become visible Steam entries marked as family-shared

#### Scenario: No family group
- **WHEN** the account belongs to no Steam Family
- **THEN** the family catalog is empty and the owned catalog still succeeds

#### Scenario: Owned and shared
- **WHEN** a family-shared app is also in the account's owned catalog
- **THEN** the entry is marked owned and not family-shared

#### Scenario: Leave a family
- **WHEN** a successful family sync no longer lists a previously shared game
- **THEN** that entry loses its family-shared fact and disappears unless it is installed or owned

### Requirement: Catalog failures are isolated
A failed owned catalog fetch SHALL leave the previous owned facts unchanged. A failed family fetch SHALL leave the previous family facts unchanged and SHALL NOT fail the owned catalog or the installed scan. A completed sync SHALL replace only the fact set it covers.

#### Scenario: Owned catalog unreachable
- **WHEN** the owned catalog request fails
- **THEN** previously owned games remain visible and the provider records a catalog failure

#### Scenario: Family catalog fails
- **WHEN** the family catalog request fails while the owned catalog succeeds
- **THEN** owned games update, previously shared games remain, and Stores shows a family warning

#### Scenario: Installed scan fails
- **WHEN** the installed scan fails while the catalog succeeds
- **THEN** installed facts stay as they were and owned and family facts update

### Requirement: Independent installed, owned and family facts
The library SHALL represent installed, owned, and shared as independent facts for the same provider entry. The shared fact covers games the account can play through the provider's declared shared access, such as Steam Family, without owning them. An entry SHALL be visible when at least one fact is true. A completed installed scan, owned sync, or shared sync SHALL update only its own fact set.

#### Scenario: Catalog-only game
- **WHEN** a game is owned but not installed
- **THEN** its entry is visible with an empty install folder

#### Scenario: Uninstalled but owned
- **WHEN** an owned game is uninstalled and a later installed scan no longer finds it
- **THEN** the entry stays visible as owned and is no longer installed

#### Scenario: Installed but not owned
- **WHEN** an installed Steam game is not in the owned or shared catalogs
- **THEN** the entry stays visible as installed

#### Scenario: Failed installed scan
- **WHEN** the installed scan fails
- **THEN** installed facts are unchanged, including entries that were installed before the failure

#### Scenario: Provider without shared access
- **WHEN** a provider that declares no shared access completes a catalog sync
- **THEN** none of its entries is shared and only its owned facts change

### Requirement: Catalog entries keep identity and matches
A catalog entry SHALL use the same `<provider>:<store id>` key as an installed entry for the same app. It SHALL preserve the entry's first-seen time, chosen match, automatic match, cover, and playtime history when facts change or the entry is temporarily invisible. Clearing ownership SHALL NOT delete entries.

#### Scenario: Install a catalog game
- **WHEN** a catalog-only game is installed and the next scan finds it
- **THEN** the same entry becomes installed and keeps its match and cover

#### Scenario: Catalog game disappears
- **WHEN** an owned game is removed from the catalog
- **THEN** the entry becomes invisible but its match and cover are kept for a later re-add

#### Scenario: Sign out
- **WHEN** the Steam account signs out
- **THEN** owned and family-shared facts are cleared and entries, matches, and covers are kept

### Requirement: Catalog sync follows scans and account changes
A catalog sync SHALL be requested for every scan of a provider with a catalog and when its account becomes connected. An explicit rescan or Stores refresh SHALL request it too. Only one catalog sync per provider SHALL run at a time, and requests made while one runs SHALL coalesce.

#### Scenario: Startup
- **WHEN** the application starts with a connected account and cached catalog
- **THEN** the cached games are visible before the fresh catalog request finishes

#### Scenario: Manual rescan
- **WHEN** the user chooses Rescan
- **THEN** installed games and the owned and family catalogs are refreshed

#### Scenario: Background scan
- **WHEN** a periodic background scan runs shortly after a successful catalog sync
- **THEN** the catalog request may be skipped while installed games are still scanned

#### Scenario: Concurrent request
- **WHEN** another catalog sync is requested while one is running
- **THEN** no second request starts and the running result is used

### Requirement: Stores declare shared catalog access
A store's manifest with a catalogue MAY name shared access with its `shared_label`, such as Steam's
`Steam Family`. The application SHALL show shared games and shared-catalogue failures only for a
store whose manifest names it.

#### Scenario: Steam declares its family label
- **WHEN** the Steam manifest names `shared_label` as `Steam Family`
- **THEN** the application shows family-shared Steam games under that label

#### Scenario: A store without shared access
- **WHEN** a store's manifest names no `shared_label`
- **THEN** the application asks for no shared games and shows no shared group

### Requirement: Steam Linux execution facts

On Linux the Steam scan SHALL report, for every installed game, whether it runs natively or
through Proton, the effective tool or runtime, and whether native Linux and Windows builds exist,
using the files, precedence and fields in `docs/steam-linux-execution.md`. It SHALL NOT write
Steam files or use the network, SHALL omit a fact it cannot establish except where the last-known
rule applies, and SHALL still list the game.

#### Scenario: Native game and its runtime
- **WHEN** a game is installed as its Linux build and runs in a Steam Linux Runtime
- **THEN** the record reports native execution, names the runtime when known, and reports a native build

#### Scenario: Proton game and its version
- **WHEN** a game is installed as its Windows build and Steam resolves a Proton tool for it
- **THEN** the record reports Proton execution and the tool's proper name, such as `Proton 9.0`

#### Scenario: Both builds exist
- **WHEN** a game publishes a native Linux build and a Windows build and the user runs it through Proton
- **THEN** the record reports Proton execution, the Proton tool, and that the native build is available

#### Scenario: Per-app tool choice
- **WHEN** the user selected a compatibility tool for one app in Steam's properties
- **THEN** that tool wins over Steam's default mapping for that app

#### Scenario: Default tool
- **WHEN** a Windows-only app has no per-app choice and Steam's default mapping applies
- **THEN** the record reports the default Proton tool instead of leaving the game unknown

#### Scenario: No Proton default
- **WHEN** a Windows build has neither a per-app choice nor a global Proton default
- **THEN** the record reports the Windows build and omits the Proton tool name instead of inventing one

#### Scenario: Two Steam accounts
- **WHEN** two local Steam accounts have different platform overrides for the same game
- **THEN** the most recently used account's override decides the record's reported platform

### Requirement: Execution facts survive an unreadable scan

When a required local Steam source is unreadable or unsupported, the scan SHALL keep the execution
facts it last resolved for an installed game instead of clearing them, and SHALL NOT invent facts
for a game that never had them. The next scan that reads every source SHALL replace the retained
facts, including removing a fact that no longer applies.

#### Scenario: Transient unreadable source
- **WHEN** a scan cannot read a required local file but a previous scan resolved facts for the same installed game
- **THEN** the record keeps the last known execution facts instead of dropping the badge

#### Scenario: First scan has no facts
- **WHEN** the first scan cannot read the required sources
- **THEN** no execution facts are reported and the games still appear

#### Scenario: Next readable scan replaces them
- **WHEN** a later scan reads every source and the game's build or tool changed
- **THEN** the record reports the new facts, including the absence of a build that no longer exists

#### Scenario: Custom compatibility tool
- **WHEN** the resolved tool is a custom tool declared under the Steam root's `compatibilitytools.d`
- **THEN** the record reports that tool's declared display name

#### Scenario: Tool outside the Steam root
- **WHEN** the selected tool is not declared in the root's `compatibilitytools.d`
- **THEN** the record names it by its sanitized mapping id instead of a generic `Proton`

#### Scenario: Forced build platform
- **WHEN** the user forced the Windows build of a dual-build game
- **THEN** the record reports Proton execution even though a native build exists

#### Scenario: Shared depot does not misclassify the build
- **WHEN** a native game's manifest also installs a shared Steamworks depot or a DLC depot
- **THEN** the record still reports native execution instead of classifying the game as a Windows build

#### Scenario: Unsupported local data
- **WHEN** the app cache has a version or layout the host does not support, or a needed file is unreadable
- **THEN** the affected facts are absent, the games still appear, and no network request or Steam write happens

#### Scenario: Several Steam installations
- **WHEN** native and Flatpak Steam both list the same library folder
- **THEN** each game's facts are read from the Steam installation that produced its record

### Requirement: Provider details action

A store's manifest MAY name an optional `details` address. The application SHALL open only the URI
that template produces, as one argument without a shell, and SHALL refuse to open when the manifest
names none or a required field is missing. Details SHALL NOT change Play or Install.

#### Scenario: Steam game page
- **WHEN** the Steam manifest names its details address and the user opens a game's details
- **THEN** the OS opens `steam://nav/games/details/<id>` and nothing else runs

#### Scenario: No details declaration
- **WHEN** a store's manifest names no details address
- **THEN** no details entry point is offered for its games

#### Scenario: Missing template field
- **WHEN** the details address needs a field the record lacks
- **THEN** the action is unavailable, explains why, and nothing is opened

#### Scenario: Reserved characters
- **WHEN** a details value contains reserved characters
- **THEN** the application refuses the address and nothing is opened

#### Scenario: Missing handler
- **WHEN** the OS has no handler for the details scheme or opening fails
- **THEN** the application shows a localized error and leaves the library unchanged

### Requirement: Steam tool apps never become games

On Linux the Steam scan SHALL exclude an installed app whose appinfo `common.type` is `tool`,
`config` or `dlc` even when its id is absent from the manifest's `exclude_ids`, and SHALL keep
`exclude_ids` authoritative for catalogue records and non-Linux scans. A missing or unsupported
appinfo SHALL fall back to `exclude_ids`; an app of type `game` SHALL never be hidden by the type
rule.

#### Scenario: A new Steam Linux Runtime is installed
- **WHEN** Steam installs Steam Linux Runtime 4.0 (`4183110`) and Proton 11.0 (`4628710`)
- **THEN** neither appears as a library entry, from the installed scan or from the owned catalogue

#### Scenario: Appinfo identifies a tool
- **WHEN** an installed app's appinfo `common.type` is `tool`, `config` or `dlc` and its id is not listed
- **THEN** the scan leaves it out while the other installed games still appear

#### Scenario: A game keeps its game type
- **WHEN** an installed app's appinfo `common.type` is `game`
- **THEN** the type rule keeps it and the rest of the scan is unchanged

#### Scenario: Appinfo is unavailable
- **WHEN** the appinfo cache is missing, unreadable or an unsupported version
- **THEN** only the manifest's `exclude_ids` apply and an unknown app is not hidden by a guessed type

### Requirement: Store detection reports its location
A provider's scan MAY report where the store is installed and how many library folders it uses. When
reported, the application SHALL keep the latest values with the scan result and show them in
Settings. A provider that does not report them SHALL be shown with its installed count only. The
values SHALL be informational and SHALL NOT change which folders are scanned.

#### Scenario: Steam with several libraries
- **WHEN** the Steam scan reads `libraryfolders.vdf` under `C:\Program Files (x86)\Steam` with four library folders
- **THEN** the scan result reports that path and four library folders

#### Scenario: Provider without location
- **WHEN** a provider's scan succeeds without reporting a location
- **THEN** Settings shows the store as detected with its installed count and no path

#### Scenario: Store not installed
- **WHEN** a provider's scan finds no installation
- **THEN** no location is reported and Settings shows the store as not found
