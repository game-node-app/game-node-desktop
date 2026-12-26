# desktop-plugin-permissions Specification

## Purpose

Decide what a plugin may ask of the application, keep that decision per GameNode account, and say
plainly what the permissions do and do not do.

## Requirements

### Requirement: A permission is asked for in the manifest

A `plugin.json` SHALL name each permission it uses with a reason, whether it is required, what
happens without it, and its scope where the permission has one. An unknown permission SHALL be
refused at import. A permission that only an official plugin may have SHALL be refused for a
plugin of the user.

#### Scenario: An unknown permission
- **WHEN** a package asks for a permission that the application does not know
- **THEN** the manifest is refused and the review names it

#### Scenario: A permission of official plugins only
- **WHEN** a package of the user asks for a store sign-in, a launch address, a store number or
  play time
- **THEN** the manifest is refused

#### Scenario: A permission of the other kind
- **WHEN** an extension asks for a provider permission, or a provider asks for an extension one
- **THEN** the manifest is refused

### Requirement: Nothing is given without the user

A plugin that the user installed SHALL have no permission until the user grants it. Required
permissions SHALL be granted with the installation and cannot be dropped while the plugin is
installed; optional ones SHALL be chosen in the review and changed later on the page of the
plugin. Official plugins SHALL have what their manifest names.

#### Scenario: An optional permission is refused
- **WHEN** the user installs a plugin and leaves an optional permission off
- **THEN** the calls that need it are refused and the other calls work

#### Scenario: A required permission
- **WHEN** a required permission is off, as after a new version asks for another one
- **THEN** the plugin does not run and the page explains which permission is missing

### Requirement: The grants belong to the GameNode account

The permissions, the folders and programs that the user gave, the launches and the names that a
plugin gave to games SHALL belong to the GameNode account that was signed in when the user gave
them. A different account SHALL start with nothing.

#### Scenario: Back to the first account
- **WHEN** the user signs out and signs in again as the first account
- **THEN** its grants are there again

### Requirement: What a permission allows

The application SHALL let a plugin ask only what its granted permissions allow. Each permission
SHALL cover the methods that its name states, and no other. `library.write` SHALL be the one that
lets a plugin show another name for a game.

#### Scenario: Reading the library
- **WHEN** a plugin has `library.read` and not `library.write`
- **THEN** `library.list`, `library.get` and `artwork.get` work, and `library.rename` and
  `library.hide` are refused

#### Scenario: Changing files of a game
- **WHEN** a plugin has no `tools.write`
- **THEN** `tools.apply` and `tools.remove` are refused

#### Scenario: A folder of the user
- **WHEN** a plugin with `files.read` asks for a folder, and the user chooses one
- **THEN** the plugin can list and read inside that folder only, and a link that leads out of it is
  refused

#### Scenario: A network origin
- **WHEN** a plugin with `network.fetch` names an origin that its manifest does not declare
- **THEN** the call is refused, and so is a redirect to an origin it does not declare

### Requirement: A permission is not a sandbox

A permission SHALL limit what a plugin asks **of the application**. A plugin SHALL remain a normal
program of the user, and the system SHALL NOT stop it from using files or the network directly.
The review and the page of a plugin SHALL state this, with the `native_access` of the manifest and
the fingerprint of the publisher.

#### Scenario: Files denied, files still reachable
- **WHEN** the user refuses `files.write` to a plugin that declares native access to files
- **THEN** the application explains that writes through the application are refused while the
  program may still write through the system

#### Scenario: Native access is named
- **WHEN** a plugin declares `files`, `network`, `process`, `registry` or `dbus`
- **THEN** the review and the page show those as access outside the application

### Requirement: A notification stays inside the application

`notifications.publish` SHALL show a message inside the application only. It SHALL NOT reach the
desktop of the system, and it SHALL be limited to five a minute for each plugin.

#### Scenario: More than five notes
- **WHEN** a plugin publishes a sixth note within a minute
- **THEN** it receives `rate_limited` and the earlier notes stay

### Requirement: The store sign-in belongs to its store

The application SHALL give a provider only the sign-in of its own store. No plugin SHALL receive
the GameNode session. A store sign-in window SHALL exist only for an official plugin.

#### Scenario: A provider asks for a session
- **WHEN** a plugin asks the application to open a sign-in window
- **THEN** it has no way to ask, because the sign-in window comes from the manifest and only an
  official manifest may name one

#### Scenario: Another store's games
- **WHEN** the Epic provider asks for the Epic games of the account
- **THEN** it uses the Epic credential and never the Steam one

### Requirement: A signature is checked, and its strength is stated

The application SHALL check the signature of a package and of an update list with Blood's own
Ed25519 before anything runs. The documentation SHALL state that this implementation had no
independent audit.

#### Scenario: Unsigned file
- **WHEN** the signature of a package does not match its bytes and the publisher key
- **THEN** the package is refused

#### Scenario: Limits are documented
- **WHEN** a reader looks for the strength of the signature check
- **THEN** the documentation says that the Ed25519 implementation is Blood's own and was not
  independently audited

### Requirement: Secrets stay out of sight

A plugin SHALL NOT see the GameNode session, a store credential of another store, or request
headers of the application. The application SHALL NOT write a credential, a cookie or a token to a
log, a snapshot or an error message.

#### Scenario: A plugin reads its own storage
- **WHEN** a plugin asks `storage.get` for a key
- **THEN** it reads the private files of that plugin for that account only

#### Scenario: Log of a failure
- **WHEN** a plugin call fails
- **THEN** the log names the plugin, the method and the code, and no header, cookie or token

### Requirement: A write changes only the named file

`files.write` SHALL change only the file that the plugin named. It SHALL be whole or not happen, SHALL NOT use or replace
another file of the folder, and SHALL keep the access rights of a file that is replaced. Values that the application keeps
for a plugin SHALL be readable only by the user.

#### Scenario: A file with a similar name

- **WHEN** a plugin writes `save.dat` and the folder also has `save.dat.new`
- **THEN** `save.dat` has the new content and `save.dat.new` is unchanged

#### Scenario: The write fails

- **WHEN** the disk is full during a write
- **THEN** the old file is still there and the call answers with an error

### Requirement: The own kinds of shared data

Without asking, a plugin SHALL have only the kinds that are its own id and one more part. Every other kind SHALL be in the
`scope.kinds` of the permission, also when it starts with the id of the plugin. This SHALL hold for `data.publish`,
`data.remove`, `data.get` and `data.list`.

#### Scenario: A plugin whose id is the start of another one

- **WHEN** the plugin `com.example` asks for the kind `com.example.shelf.games` without naming it in its scope
- **THEN** the call is refused, and `data.list` does not show that kind

#### Scenario: The kind of the plugin itself

- **WHEN** the plugin `com.example.shelf` publishes the kind `com.example.shelf.games`
- **THEN** the value is kept

### Requirement: Finding games needs its permission

The application SHALL ask a store plugin of the user for its installed games only while the plugin has
`library.discovery`. Without the permission the store SHALL behave like a stopped store: its saved games stay on this
computer, and the application SHALL NOT report a failure.

#### Scenario: The user takes the permission away

- **WHEN** the user turns off `library.discovery` for a store plugin
- **THEN** the store is not scanned any more, and a scan that still runs changes nothing

#### Scenario: The permission comes back

- **WHEN** the user turns the permission on again
- **THEN** the application scans the store
