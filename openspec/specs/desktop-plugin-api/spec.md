# desktop-plugin-api Specification

## Purpose

Define what the application and a plugin say to each other: one JSON message per line, which side
asks what, how long an answer may take, the limits, and the codes of a refusal. A plugin in any
language follows this, with or without `gn.plugin_sdk`.

## Requirements

### Requirement: One JSON message per line

Each message SHALL be one JSON object in one line of UTF-8, at most 16 MiB. Standard output SHALL
hold messages only. Standard error SHALL be free for the plugin, and the application SHALL NOT keep
it: a plugin writes to the log with `log.write`.

#### Scenario: A question and its answer
- **WHEN** the application asks `scan`
- **THEN** it writes `{"id":1,"method":"scan","params":{"last":{}}}` and the plugin answers
  `{"id":1,"result":{"records":[]}}`

#### Scenario: A line that is not a message
- **WHEN** a line is not a JSON object with a method or a matching id
- **THEN** the question fails with the code `bad_message`

#### Scenario: A line that is too long
- **WHEN** a message grows past the line limit before its end
- **THEN** the plugin is ended and the question fails

### Requirement: Both sides may ask

The application and the plugin SHALL each be able to ask, and each SHALL count its own `id`. A
message with a `method` and no `id` SHALL be an event, and nobody answers it. A plugin MAY ask the
application while it answers a question.

#### Scenario: The plugin asks while it answers
- **WHEN** a provider asks `storage.get` inside its answer to `scan`
- **THEN** the application answers that call and the `scan` answer still arrives

#### Scenario: An event
- **WHEN** the application sends a message with a method and no id
- **THEN** the plugin treats it as an event and sends no answer

### Requirement: A broken stored value is no value
When a file in the private storage of a plugin is not one whole JSON value, `storage.get` SHALL answer with the value `null`,
as for a key that does not exist.

#### Scenario: File cut by a power loss
- **WHEN** a plugin asks `storage.get` for a key whose file is empty or cut
- **THEN** it gets `{"value":null}` at once and can store a new value

### Requirement: The first message is the start event

The first message SHALL be the event `start`, whose `params` hold `api`, the version of the
messages of the application, `app_version`, `plugin_id`, `os`, `locale`, `home`, `roots` and
`granted`. `roots` SHALL hold the places of `provider.roots` on this computer, which may not exist.
`granted` SHALL hold the permissions that the user gave.

#### Scenario: Start of a provider
- **WHEN** the application starts a store plugin
- **THEN** the first line names the API version, the plugin id, the system, the language, the home
  folder and the real store places

#### Scenario: Roots that do not exist
- **WHEN** a place of the manifest is absent on this computer
- **THEN** it is still named in `roots` and the plugin decides what to do

### Requirement: The closing of the input ends the plugin

When the application closes the standard input, the program SHALL end. The application SHALL wait
about two seconds and then stop it.

#### Scenario: End of a job
- **WHEN** the answer to a scan has arrived
- **THEN** the application closes the input and the program ends

### Requirement: A store answers these questions

A provider SHALL answer `scan`, and MAY answer `session`, `owned`, `shared`, `counters`,
`achievements` and `sign_out`. `scan` SHALL be open to every plugin; the others SHALL need the
permission of their manifest.

#### Scenario: Scan
- **WHEN** the application asks `scan` with the `fields` of the games found before, by id
- **THEN** the answer holds `records`, and may hold `root` and `folders` of the store and `keep` of games whose stored entries stay unchanged

#### Scenario: Partial scan
- **WHEN** a scan could read only a part of its sources and names the unread games in `keep`
- **THEN** the application leaves the stored entries of those ids unchanged and applies the records of the rest

#### Scenario: Session
- **WHEN** the application asks `session` with a credential
- **THEN** the answer names the account, a name, a token kept in memory and the credential to keep

#### Scenario: Owned and shared games
- **WHEN** the application asks `owned` or `shared` with a session
- **THEN** the answer holds the games with their id, name and named fields

#### Scenario: Counters
- **WHEN** the application asks `counters` with a session or with null
- **THEN** the answer holds the seconds of each game, and its first and last played times when the store tells them

#### Scenario: Achievements of one game
- **WHEN** the application asks `achievements` with the session, the game id and the language
- **THEN** the answer says whether the game has achievements and lists them

### Requirement: An extension answers these questions

The application SHALL open an extension for an event, a form or its own window. An event SHALL name
one of the `events` of the manifest. A form SHALL need `configuration.declarative`; the plugin's own
window SHALL need `configuration.external`.

#### Scenario: An event
- **WHEN** a game stops and the extension declares `game.stopped`
- **THEN** it receives `{"method":"event","params":{"name":"game.stopped","data":{"key":"…"}}}`

#### Scenario: A resident extension
- **WHEN** the manifest declares `resident`
- **THEN** the extension stays open and its events come as messages without an id

#### Scenario: The form of a plugin
- **WHEN** the user opens the settings of a plugin that declares a form
- **THEN** the plugin answers `settings.form` with at most 64 fields of the kinds text, toggle,
  number and choice, and the application draws them

#### Scenario: The values of the form
- **WHEN** the plugin asks `settings.get`
- **THEN** it receives the values that the user saved, all as text

### Requirement: The time of an answer is bounded

A question to a store SHALL be answered within five minutes. An event SHALL be answered within two
minutes, a form within one minute, and the plugin's own window within thirty minutes.

#### Scenario: An answer that comes too late
- **WHEN** a store does not answer within five minutes
- **THEN** the question fails with the code `slow` and the program is ended

### Requirement: The codes of a refusal

The application SHALL answer a refused call with `{"id":n,"error":{"code":"…","message":"…"}}`. The
codes SHALL be `permission_denied`, `bad_params`, `not_found`, `unsupported`, `too_large`, `full`,
`storage`, `network`, `rate_limited`, `account`, `chosen_by_user`, `denied`, `slow` and `stopped`.

#### Scenario: Permission not given
- **WHEN** a plugin calls a method whose permission the user did not give
- **THEN** it receives `permission_denied` and nothing happens

#### Scenario: The user says no
- **WHEN** the user refuses a folder, a program or a launch that a plugin asked for
- **THEN** it receives `denied`

#### Scenario: The choice of the user stays
- **WHEN** a plugin tries to match a game that the user matched by hand
- **THEN** it receives `chosen_by_user`

### Requirement: The codes of a store failure

A provider that fails SHALL answer with one of `unreachable`, `rate_limited`, `server`, `expired`,
`privacy`, `changed`, `invalid_credential`, `shared_unavailable`, so that the application can
explain the failure and keep the stored games.

#### Scenario: The store is unreachable
- **WHEN** the network fails while a catalog is read
- **THEN** the answer names `unreachable` and the stored catalog stays visible

#### Scenario: The session expired
- **WHEN** the store rejects the credential
- **THEN** the answer names `expired` and the account shows that a new sign-in is needed

#### Scenario: The store changed its answer
- **WHEN** the store page or the JSON no longer has the expected shape
- **THEN** the answer names `changed` and the stored facts stay

### Requirement: The limits of a message

The application SHALL hold the values of one plugin in at most 256 keys of 1 MiB. `network.fetch`
SHALL read at most 8 MiB of a body. `files.read` SHALL read at most 8 MiB of one file and
`files.list` SHALL list at most 4096 entries of one folder. A form SHALL have at most 64 fields.
A plugin SHALL have at most 20 notes waiting in the application.

#### Scenario: Too large
- **WHEN** a plugin sends a value above 1 MiB
- **THEN** it receives `too_large` and the value is not kept

#### Scenario: No room for more values
- **WHEN** a plugin that already holds 256 values adds another key
- **THEN** it receives `full`

#### Scenario: Notes beyond the limit
- **WHEN** more than 20 notes wait for the user
- **THEN** the oldest are dropped

### Requirement: A game record is bounded

A scan answer SHALL hold at most 50 000 records. A record SHALL have an id of one line, at most 256
characters, and a record without a usable id SHALL be left out. A record id that repeats within one
answer SHALL be kept once. A record MAY give the size of the game in `size_bytes`, one named program
in `executable`, and `local_only` in its fields.

#### Scenario: A record without an id
- **WHEN** a provider sends a record with an empty id or with a line end in its id
- **THEN** the application leaves that record out and keeps the rest

#### Scenario: A program inside a game folder
- **WHEN** a record names a `target` with a `root`, a `path` and arguments
- **THEN** the application asks the user before it starts that program the first time
