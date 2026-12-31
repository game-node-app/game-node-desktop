# desktop-local-state Specification

## Purpose

Keep non-secret GameNode Desktop state durable in an application-owned local database, with predictable initialization and migrations that preserve existing user settings.

## Requirements

### Requirement: Initialize persistent local state
The application SHALL keep its SQLite database in the data folder of the user and SHALL bring it to the
current shape, with ordered and numbered migrations, before it is used. A new database SHALL start with
the defaults and no game record.

#### Scenario: First launch
- **WHEN** the application starts without an existing local database
- **THEN** it creates a database at the per-user application-data location and applies all current migrations
- **AND** the shell can open without downloading library data

### Requirement: Keep the data in a relational model
The database SHALL have one table for each kind of thing. Lists SHALL be rows of their own table, and a
column SHALL NOT hold a list or an object as text. The only exception is the manifest of an installed
plugin, which is a signed document of its publisher. Tables SHALL be STRICT. Words, switches and columns
that belong together SHALL have a CHECK. What belongs to a GameNode account and the parts of a larger
thing SHALL refer to it with a foreign key, so that no part stays without its owner.

#### Scenario: A plugin is removed
- **WHEN** the user removes an installed plugin
- **THEN** its versions, permissions, folders, programs and names leave the database with it

### Requirement: Save each change whole
One action of the user or one answer of a server SHALL be saved whole or not at all. A scan SHALL write
only the games that it changed.

#### Scenario: A value outside of the model
- **WHEN** a change has a word or a reference that the model does not know
- **THEN** the database refuses the whole change and the user sees that it was not saved

#### Scenario: Many changes of the library at once
- **WHEN** a sync changes thousands of favorites, and the app writes them together
- **THEN** they are saved in their order, and one that the database refuses takes no other one with it

#### Scenario: A scan without changes
- **WHEN** a scan finds the same games with the same facts
- **THEN** no game is written again, also not because the scan has a new time

### Requirement: Apply each migration once
The application SHALL record the completed versions and apply each pending migration in order, in one
transaction. Before the first of them it SHALL copy the database, as `desktop-data-copies` describes;
without that copy no migration SHALL run. Reopening a current database SHALL NOT run a migration
again and SHALL NOT reset what is stored.

#### Scenario: Reopen current database
- **WHEN** the application opens a database that already has the current schema
- **THEN** it preserves settings and migration history without rerunning completed migrations

#### Scenario: Upgrade an older schema
- **WHEN** the application opens a supported older database
- **THEN** it makes a copy of the file, and then the pending migrations run in order and preserve
  existing settings

#### Scenario: The copy cannot be made
- **WHEN** an older database is opened and the disk has no room for the copy
- **THEN** no migration runs, the file stays as it is, and the application says why its data is not
  open

### Requirement: Fail safely on unusable local data
If database access or a migration fails, the application SHALL report the local-storage problem without deleting or replacing the existing database. It SHALL reject a schema newer than it supports without modifying it.

#### Scenario: Migration fails
- **WHEN** a migration encounters an error
- **THEN** its changes are rolled back, earlier committed data remains intact, and normal startup does not proceed against a partially migrated schema

#### Scenario: Binary is older than the database
- **WHEN** the application opens a database with an unsupported newer schema
- **THEN** it reports that incompatibility and leaves the database unchanged

### Requirement: Never replace what could not be read
After a read that failed, the application SHALL save nothing more in that run, because it knows less than
the file and its next change would replace what it could not read. It SHALL show a notice that stays until
the user closes it, with a way to open the data folder and, for data that cannot be read, to go back to a copy. A change that could not be saved SHALL also be shown.

#### Scenario: A value that cannot be read
- **WHEN** a stored value cannot be read in the present shape
- **THEN** the application opens without the saved data, says so, and changes nothing in the file
- **AND** a preference that the user changes goes back to its former value

#### Scenario: The disk is full
- **WHEN** a change cannot be written
- **THEN** the user sees that the last change will be lost, and later changes are tried again

### Requirement: Persist foundation preferences without credentials
The local database SHALL retain window geometry and library layout across restarts. It SHALL NOT contain session tokens, Steam session cookies, Steam web API tokens, authentication callback URLs, or pending sign-in secrets. It MAY contain the last signed-in GameNode account's id and display name and the last connected Steam account's id and display name, so that the cached library and account card can open before verification.

#### Scenario: Settings survive restart
- **WHEN** window geometry and library layout have been saved and the application restarts
- **THEN** those saved values are available before window initialization

#### Scenario: Authentication changes
- **WHEN** the user signs in, restores a session, or signs out
- **THEN** the database contains no authentication credential or complete callback URL

#### Scenario: Steam authentication changes
- **WHEN** the user connects, refreshes, or signs out of Steam
- **THEN** the database contains no Steam cookie, API token, or complete Steam login URL

#### Scenario: Steam identity survives restart
- **WHEN** the application restarts with a stored Steam credential
- **THEN** Stores can show the last connected Steam account name while the session is being checked, and the database contains no cookie or token

#### Scenario: Steam sign-out
- **WHEN** the user signs out of Steam
- **THEN** the stored Steam credential is removed and the record of the last GameNode account is unchanged

#### Scenario: Sign-out
- **WHEN** the user signs out of GameNode
- **THEN** the record of the last signed-in account is removed, and the cached library of that account is not shown until it signs in again

### Requirement: Persist the library cache per account
The local database SHALL hold each detected entry with independent installed, owned and shared facts,
the result of the last installed scan and of the last catalogue sync for each store, and the matches.
A chosen match SHALL belong to one GameNode account. Covers SHALL be files in the account folder
under the data folder. Signing out SHALL keep the entries, the matches, the covers and the play time
for a later sign-in.

#### Scenario: Restart with a scanned library
- **WHEN** the application restarts after a completed scan and catalog sync
- **THEN** the library entries, ownership facts, matches and cover files are available before the next scan finishes

#### Scenario: A database of an earlier version
- **WHEN** a database of an earlier version is opened
- **THEN** the migrations that it lacks run in order and what is already stored is kept

#### Scenario: Another GameNode account
- **WHEN** a different GameNode account signs in under the same OS user
- **THEN** it reads its own stored library, and the first account's entries and matches stay for it

#### Scenario: The library of a guest
- **WHEN** nobody is signed in
- **THEN** the library, the play time and the choices are kept in a local account of this PC, and the
  next account that signs in gets them

#### Scenario: Steam sign-out keeps matches
- **WHEN** the user signs out of Steam
- **THEN** owned and family-shared facts are cleared while entries, matches, covers, and playtime are kept

### Requirement: Persist Steam catalog facts and sync results
The database SHALL hold independent installed, owned and shared facts for each entry, and the
result of the last owned and shared catalogue sync of each store with its error. A missing sync result
SHALL mean never synced.

#### Scenario: Restart with a synced catalog
- **WHEN** the application restarts after a successful owned and family sync
- **THEN** the cached owned and family facts are visible before any Steam request finishes

#### Scenario: Catalog failure
- **WHEN** a catalog sync fails
- **THEN** the previous owned or family facts are kept and the failure category is stored for Stores

#### Scenario: Never synced
- **WHEN** a provider has no catalog sync record
- **THEN** its installed games are shown and owned and family facts are treated as unknown, not as an empty library

#### Scenario: Steam account change
- **WHEN** a different Steam account connects on the same OS user
- **THEN** the previous ownership facts are replaced while entries, matches, covers, and playtime history are kept

### Requirement: Separate Steam credential storage
The Steam session cookie SHALL use a credential slot and storage location separate from the GameNode session. On the Linux private-file fallback it SHALL be a separate file under the 0700 private directory, created with 0600 permissions, and never following a symlink. It SHALL NOT be written to the SQLite database, settings, backups, logs, or snapshots.

#### Scenario: Separate slots
- **WHEN** the user signs out of Steam
- **THEN** the Steam credential is removed and the GameNode session credential is unchanged

#### Scenario: Linux private file
- **WHEN** the Steam credential is stored in the private-file fallback
- **THEN** its parent directory is 0700 and the file is 0600

#### Scenario: Symlinked credential path
- **WHEN** the Steam credential path is replaced by a symbolic link
- **THEN** reading and writing the credential fail instead of following the link

#### Scenario: No database secrets
- **WHEN** the Steam account connects or refreshes
- **THEN** the database contains no Steam cookie or short-lived API token

### Requirement: Persist playtime per account
The local database SHALL store the play sessions, open ones with their last checkpoint, the counters read from the stores, and what GameNode last accepted: the store totals with their first played dates, and the measured totals. Each SHALL belong to the library of one account or of the guest. Signing out SHALL keep them for a later sign-in by the same account. The database SHALL NOT store process lists or command lines.

#### Scenario: Restart with sessions
- **WHEN** the application restarts after recorded play
- **THEN** the same sessions, with the same ids and times, are still there

#### Scenario: Same account signs in again
- **WHEN** an account signs out and later signs in again on the same PC
- **THEN** its sessions and accepted totals are available again

#### Scenario: A database without play time
- **WHEN** a database that holds no session and no total is opened
- **THEN** each entry starts with no play time and the other data is unchanged

### Requirement: Persist sync preferences
The local database SHALL keep the "Sync with GameNode" switch and whether its explanation was dismissed, also the part about measured play time. A database without these values SHALL behave as sync on and explanation not yet dismissed. A value that cannot be read SHALL NOT be replaced, so that a user's opt-out is never lost.

#### Scenario: Sync setting survives restart
- **WHEN** the user turns sync off and restarts the application
- **THEN** sync is off before any playtime could be submitted

#### Scenario: A database without the sync value
- **WHEN** a database that holds no sync value is opened
- **THEN** sync is on and its explanation has not been dismissed

### Requirement: Persist playtime source
The database SHALL persist the PC-wide `playtime_source` preference across restarts and accounts.
A missing value SHALL select Store.

#### Scenario: Internal survives restart
- **WHEN** the user selects Internal and restarts
- **THEN** Internal is selected before tracking or submitting starts

#### Scenario: Missing source
- **WHEN** the source setting is missing
- **THEN** Store is selected

### Requirement: Persist manual installations and discovery decisions
Local storage SHALL retain stable manual installation ids, approved launch/tracking settings, watched roots, candidates and ignore decisions across restarts. Repair SHALL update an existing registration transactionally. GameNode chosen matches SHALL remain account-specific; local registrations and discovery settings SHALL belong to the Windows user and never contain credentials.

#### Scenario: Restart after add and ignore
- **WHEN** the user adds one game, ignores another candidate and restarts
- **THEN** the added entry returns with its settings and the ignored candidate is not suggested again

#### Scenario: Another GameNode account
- **WHEN** a different GameNode account signs in under the same Windows user
- **THEN** it sees local installations and OS-local save protection but does not inherit the previous account's catalog choices or playtime

### Requirement: Persist evidence separately from user choices
The application SHALL cache inferred title evidence, automatic catalog matches, provenance and the evidence revision used to obtain them. User choices SHALL remain separate and authoritative. Executable or installation changes SHALL invalidate stale automatic work without erasing chosen catalog matches.

#### Scenario: Changed executable
- **WHEN** repair changes an installation's executable
- **THEN** new evidence can be gathered and obsolete inference responses cannot overwrite its current state

### Requirement: Persist save profiles and backup jobs
Local storage SHALL retain per-installation save profiles, revisions, automatic-backup preferences, backup destination, jobs and results. Backup bytes SHALL live outside SQLite under a stable installation/profile namespace independent of catalog titles. Interrupted operations SHALL be reconciled against actual archives before success is recorded or retention is applied.

#### Scenario: Crash after writing an archive
- **WHEN** an archive was committed but GameNode stopped before recording the result
- **THEN** restart discovers that archive and does not blindly repeat the same completed job

#### Scenario: Change save profile
- **WHEN** the user selects a different save profile
- **THEN** prior archives remain attached to their original profile and queued work for the old revision is cancelled

### Requirement: Persist per-game tool installations, backups and release cache metadata
The application SHALL keep each installed tool, with its files and its backups, and what the cache
holds. The database SHALL keep the releases that the last check found. A tool installation SHALL belong to one entry and one tool, of the Windows user and not of a
GameNode account, with its backups under `<data_dir>/private/tool-backups/` and the archives under
`<data_dir>/tools/cache/`.

#### Scenario: Restart with an installed game tool
- **WHEN** OptiScaler is installed on a game and the application restarts
- **THEN** the game's installed tool version, channel, target executable, proxy DLL filename, installed file digests, and backed-up original file paths are restored before any network request completes

#### Scenario: Switch GameNode account with an installed tool
- **WHEN** one GameNode account signs out and another signs in on the same PC
- **THEN** the installed tool state and `Uninstall` capability remain intact for that game installation

#### Scenario: Reconcile interrupted tool operation on startup
- **WHEN** the application starts and finds a tool installation record left in a transient `Installing`, `Updating`, or `Uninstalling` state due to a prior crash
- **THEN** startup recovery rolls back the incomplete operation using the recorded backup manifest so the game folder returns to a clean, known state

### Requirement: Upgrade preserves existing desktop data
The new schema SHALL be applied through ordered transactional migrations that preserve Steam entries, catalog facts, sync results, settings, matches and playtime. An older application SHALL refuse the newer schema without modifying it. Application uninstall SHALL preserve backups and user data under the existing keep-data policy.

#### Scenario: A database of an older version
- **WHEN** a database of an older version is opened
- **THEN** the migrations it lacks run, and the entries, matches, covers, settings and play time that it
  holds are kept

### Requirement: Persist favorites per account
The local database SHALL keep the favourite games of each account and whether GameNode has confirmed
each change. Signing out SHALL keep them for the next sign-in of the same account.

#### Scenario: Favorites survive restart
- **WHEN** the user favorites games, closes the application and opens it again
- **THEN** the same games are favorited before any network request finishes

#### Scenario: Pending change survives restart
- **WHEN** a favorite change was made offline and the application restarts
- **THEN** the change is still applied locally and still pending

#### Scenario: Same account signs in again
- **WHEN** an account signs out and later signs in again on the same PC
- **THEN** its favorites are available again

#### Scenario: A database without favourites
- **WHEN** a database that holds no favourites is opened
- **THEN** no game is a favourite and the other data is unchanged

### Requirement: Persist library organization per account
The local database SHALL keep the saved views of each account, with the name, the scope, the filters,
the sort, the grouping and the view mode, and the hidden entries. Signing out SHALL keep them for the
next sign-in of the same account, and another account SHALL NOT see them.

#### Scenario: Views and hidden games survive restart
- **WHEN** the user saves a view, hides a game, closes the application and opens it again
- **THEN** the view is in the sidebar and the game is still hidden before any network request finishes

#### Scenario: A database without views
- **WHEN** a database that holds no view is opened
- **THEN** the sidebar lists no saved view and the other data is unchanged

### Requirement: Persist the account library cache
The local database SHALL store, per account, the last complete read of the GameNode library (entry id, game, status, collections) and the account's collections, replaced together only after a complete read. Signing out SHALL keep the cache for the same account and SHALL NOT expose it to another account.

#### Scenario: Restart offline
- **WHEN** the application restarts offline after a complete account library read
- **THEN** GameNode statuses and collections are shown from the cache

#### Scenario: Another account
- **WHEN** a different GameNode account signs in
- **THEN** it does not see the first account's cached statuses or collections

### Requirement: Remember the last watched-folder check
The application SHALL remember when the watched DRM-free folders were last checked, so the status bar can show it after a restart.

#### Scenario: Restart
- **WHEN** the watched folders were checked 12 minutes before a restart
- **THEN** the status bar shows the last check as 12 minutes ago after the restart

### Requirement: Persist application preferences
The local database SHALL keep, per PC and independent of the signed-in account, the preferences of Settings: start with Windows, start minimized, close to tray, session recap, language, status bar, where to open, folder checks at start and in real time, the check for app updates, the check for tool updates and their channel, and each store's shared games. Cover size SHALL be kept with the library layout. Each SHALL have a default and SHALL load before the window opens.

#### Scenario: Preferences survive restart
- **WHEN** the user turns close-to-tray off, chooses English and Large covers, and restarts
- **THEN** closing the window quits, the interface is in English and the grid uses Large covers from the first frame

#### Scenario: Upgrade from a build without these preferences
- **WHEN** an existing database without these preferences is opened
- **THEN** every preference takes its default (autostart on, start minimized on, close to tray on, session recap on, System language, status bar on, open in Home, discovery at startup on, real-time watching on, automatic app update checks on, automatic tool checks on, Stable channel, shared games included) and existing data is unchanged

#### Scenario: A chosen scope from an earlier version
- **WHEN** a database whose "Open in" was a fixed scope such as Installed is upgraded to the version that added Home
- **THEN** that choice is kept, and only Last view becomes Home

#### Scenario: Sign-out keeps PC preferences
- **WHEN** the user signs out of GameNode and signs in with another account
- **THEN** the application preferences are unchanged

### Requirement: Persist the last sync result
The local database SHALL keep, per account, the time of the last completed playtime submission pass and its counts (games with an accepted total, stores that contributed, totals still held), so Settings can show the last sync before the next pass runs. It SHALL NOT contain any credential or server response body.

#### Scenario: Last sync after restart
- **WHEN** a submission pass completed and the application restarts
- **THEN** Settings shows that pass's time and counts before any new pass

#### Scenario: Another account
- **WHEN** a different GameNode account signs in on the same PC
- **THEN** Settings shows "Never synced" until a pass completes for that account

### Requirement: Persist waiting changes per account
The local database SHALL keep, per account, each change of a library entry and each rating that GameNode does not have, in tables of their own. It SHALL keep whether a change of an entry was made for many games at once; a change of an older version counts as made for one game. A sign-out and a new complete read of the account library SHALL keep them.

#### Scenario: Restart
- **WHEN** a status and a rating wait and the application restarts
- **THEN** both are applied before any network request finishes

#### Scenario: A database of an older version
- **WHEN** a database without these tables is opened
- **THEN** they are made empty and the other data is unchanged

### Requirement: Persist the setup of RTSS
The local database SHALL keep the values that RTSS had before the setup, the FPS limits that the application set, with the former limits, global and of each program, and the program name of each game that ran. They SHALL belong to this computer, not to the account.

#### Scenario: Removal after a restart
- **WHEN** the user sets up RTSS, restarts the application and later removes the setup
- **THEN** the values from before the setup return

#### Scenario: Former values not saved
- **WHEN** the former values cannot be read or saved
- **THEN** the application does not start the setup

#### Scenario: Sign-out
- **WHEN** the user signs out or signs in with another account
- **THEN** the setup and the limits do not change
