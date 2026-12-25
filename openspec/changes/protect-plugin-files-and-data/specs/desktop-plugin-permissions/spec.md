## ADDED Requirements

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
