# desktop-plugins Specification

## Purpose

Run stores and extensions as separate programs: keep the signed packages that the user installs,
show what each one asks for before it is installed, start one only when its files are the ones that
were installed, update it, go back, and remove it.

## Requirements

### Requirement: A plugin is a separate program

Every plugin SHALL be a program of its own with a `plugin.json`, started by the application on
demand and ended when its work is done. A plugin SHALL be a `provider`, which is a store, or an
`extension`. The application SHALL hold no code for one particular store.

#### Scenario: A store answers a scan
- **WHEN** a scan asks the Steam provider for the installed games
- **THEN** the application starts the Steam program, asks, and ends it after the answer

#### Scenario: An extension is not open
- **WHEN** no event, form or window of an extension is needed
- **THEN** its program is not running

### Requirement: Bundled and installed plugins

The plugins that come with the application SHALL be the folders with a `plugin.json` in the
`plugins` folder beside the program. The plugins that the user installs SHALL live under the
application data folder, one folder per plugin and version. Only the bundled ones SHALL be
official.

#### Scenario: Official plugin of the platform
- **WHEN** the application starts on Windows
- **THEN** it reads the bundled plugins and keeps those that name a Windows target for this
  architecture

#### Scenario: Plugin for another system
- **WHEN** a bundled `plugin.json` names no target of this system
- **THEN** that plugin is not loaded

### Requirement: Signed packages and bundles

A package SHALL be a ZIP file with `plugin.json`, the files it names, `integrity.json` holding the
SHA-256 of each file, and `signature.ed25519` over those bytes. A bundle SHALL be a ZIP with
`bundle.json` and up to eight component packages, signed once, all of one publisher key. An
imperfect package SHALL be refused whole and nothing of it SHALL run.

#### Scenario: A file of the package was changed
- **WHEN** a file does not match its SHA-256 in `integrity.json`
- **THEN** the package is refused and nothing is installed

#### Scenario: A bundle of two components
- **WHEN** a bundle holds a provider and an extension that share the publisher key
- **THEN** one review covers both and both are installed from that file

#### Scenario: A bundle of another key
- **WHEN** one component of a bundle names another publisher key than `bundle.json`
- **THEN** the whole bundle is refused

### Requirement: A review before the installation

The application SHALL show, before installing, the name, version, kind, publisher name and
fingerprint, the license and its text, the platforms, the permissions with their reason and risk,
and the native access of every component. Installation SHALL need the user's agreement to that
review. The application SHALL say that plugins are programs of the user and are not in a sandbox.

#### Scenario: First installation
- **WHEN** the user imports a package that is new
- **THEN** the review lists its parts and permissions, and the install button waits for the
  agreement

#### Scenario: Package that cannot be installed
- **WHEN** a package is for another system, needs another version of the messages, uses a reserved
  id, or its provider id is already taken
- **THEN** the review explains why and offers no install button

#### Scenario: Test key
- **WHEN** a package was signed with a key that is only for tests
- **THEN** the review marks it as signed with a test key

### Requirement: The installed version keeps its neighbour

An installation SHALL put the files of the version in their own folder and SHALL keep the version
that was there before, one only, for going back. The new files SHALL be checked again before they
replace anything.

#### Scenario: Same file as the review
- **WHEN** the user agrees to a review and the file is still the one that was read
- **THEN** the files are written, the entrypoint is made executable, and the previous version stays
  beside it

#### Scenario: File changed after the review
- **WHEN** the package file changed between the review and the agreement
- **THEN** nothing is installed and the review reports it

### Requirement: A plugin of one GameNode account

A plugin that the user installed SHALL run only while a GameNode account is signed in. Its
permissions, the folders and programs that the user gave it, the launches it may make and its
private files SHALL belong to that account and SHALL NOT be seen by another account.

#### Scenario: Another account signs in
- **WHEN** a second GameNode account signs in on the same PC
- **THEN** it has none of the first account's grants and the plugin does not run for it

#### Scenario: No account
- **WHEN** no GameNode account is signed in
- **THEN** no installed plugin runs and Settings says that it waits for an account

### Requirement: Files are checked before each start

Before every start the application SHALL compare the files of an installed plugin with the list
that was installed. A plugin whose files differ SHALL NOT start, and the page SHALL say so.

#### Scenario: Changed file
- **WHEN** a file of an installed plugin was changed on disk
- **THEN** the plugin does not start, its page reports the changed files, and the rest of the
  library keeps working

### Requirement: Update from the publisher

An update SHALL be read from the signed list at the `update_url` of the plugin, accepted only with
the key of the installed publisher and a list that is not old or expired. The application SHALL
choose the newest release for this system and this version of the messages, download it within its
size limit, check its SHA-256, and show the same review as an import.

#### Scenario: Newer release
- **WHEN** the list holds a newer release for this system and the version is newer than the
  installed one
- **THEN** the user can install it after a review that shows the permissions of the new version

#### Scenario: Another publisher key
- **WHEN** the list was signed with another key than the installed publisher's
- **THEN** the update is refused

#### Scenario: List is old or expired
- **WHEN** the list has a smaller sequence number than the last one read, or its date has passed
- **THEN** no update is offered

### Requirement: Back to the previous version

The application SHALL offer going back to the version that was kept, for one component or for every
component of a bundle. The program that runs SHALL be the one of that version.

#### Scenario: Roll back
- **WHEN** the user goes back after an update
- **THEN** the installed version becomes the previous one, the running program is ended, and the
  page shows that version

### Requirement: Removal

Removal SHALL end the running program, delete the permission record of the plugin and of every
component of its bundle, and delete the folders of every kept version. The user SHALL choose
whether the private files of the plugin go too. Removal SHALL NOT touch other plugins or the
library.

#### Scenario: Remove and keep the data
- **WHEN** the user removes a plugin and keeps its data
- **THEN** its programs are gone and its private files stay for a later installation

#### Scenario: Remove a bundle
- **WHEN** the user removes a plugin that came in a bundle
- **THEN** every component of that bundle is removed with it

### Requirement: Enabling and disabling

The user SHALL be able to stop and start an installed plugin, and the choice SHALL be kept after a
restart. A stopped plugin SHALL keep its stored games in the library; its scans, account actions
and events SHALL stop.

#### Scenario: Stop a store
- **WHEN** the user stops a store plugin
- **THEN** it does not run, its games stay in the library, and its account actions are unavailable
  until it is started again

### Requirement: An extension that keeps ending is stopped

The application SHALL count the ends of a resident extension that were not requested. An extension
that ends three times within ten minutes SHALL be stopped until the user starts it again. A plugin
that cannot start at all SHALL be stopped at once.

#### Scenario: Repeated crash
- **WHEN** an extension ends by itself three times in ten minutes
- **THEN** it is stopped, its page shows the failure, and the user can start it again

### Requirement: One failing plugin does not stop the others

A missing program, an incompatible one, a failure to start or a failure to answer SHALL be reported
for that plugin only. The application SHALL start, the library SHALL show the stored games, and the
other plugins SHALL keep working.

#### Scenario: Program missing
- **WHEN** an installed plugin has no program at its entrypoint
- **THEN** its page reports the problem and the application works without it

#### Scenario: No answer in time
- **WHEN** a plugin does not answer within the time of the question
- **THEN** the question fails with the code `slow`, the plugin is ended, and the library is
  unchanged

### Requirement: Community plugins are not reviewed by GameNode

The Plugins page SHALL say that plugins of others are not reviewed by GameNode and that only the
permissions that make sense should be granted. The origin SHALL come from the installation, never
from text of the plugin.

#### Scenario: A plugin claims to be official
- **WHEN** an installed package with an `org.gamenode.` id was not bundled
- **THEN** it is refused at import and not shown as official

### Requirement: A refused update leaves the plugin usable

When the package of an update cannot be downloaded, has another SHA-256 or is refused, the application SHALL report the
reason, keep the installed version and let the user try again without a restart. The refusal SHALL NOT change the state of
another plugin.

#### Scenario: The download fails

- **WHEN** the user updates a plugin and the package does not arrive
- **THEN** the page reports that the download failed, the installed version stays, and the user can start the update again

#### Scenario: Another plugin is being installed

- **WHEN** the update of one plugin is refused while another plugin is being installed
- **THEN** the other plugin stays busy until its own installation ends

### Requirement: A stopped extension gets no events

The application SHALL NOT start an extension for an event while the extension is stopped because it kept ending, did not
start, or has changed files. Such an event SHALL be dropped. Events SHALL arrive again after the user starts the extension.

#### Scenario: A game starts after repeated crashes

- **WHEN** a resident extension was stopped after three ends in ten minutes and a game starts
- **THEN** the program of the extension is not started

#### Scenario: The user starts the extension again

- **WHEN** the user starts the stopped extension and then a game starts
- **THEN** the extension gets the event

### Requirement: The order of versions

The application SHALL order versions by their three numbers and then by their pre-release part, as Semantic Versioning
does: numbers by value, a number before a text, fewer parts before more, and a pre-release before its release. The build part
SHALL NOT count.

#### Scenario: The tenth test version

- **WHEN** version `1.0.0-beta.9` is installed and the update list has `1.0.0-beta.10`
- **THEN** the update is offered

#### Scenario: The release after its test versions

- **WHEN** version `1.0.0-rc.2` is installed and the user imports `1.0.0`
- **THEN** the package is not refused as older
