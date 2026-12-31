# Plugins

A plugin is a separate program with a `plugin.json`. GameNode Desktop starts it, talks to it over standard
input and output, and closes it. The app has no code for a particular store: Steam, Epic Games, GOG, Heroic,
Lutris and the packages of Linux distributions are plugins too, in `packages/plugin_*`.

| Kind | Use |
|---|---|
| Provider | A store: finds installed games and, for the plugins that come with the app, the games of an account, play time and achievements |
| Extension | Adds something to the app: reads the library, keeps data, starts games, and so on |

Everything in this repository is in Blood, with `gn.plugin_sdk`. A plugin can be in any language that reads
and writes lines of text.

Plugins of the earlier editions of GameNode Desktop (messages 1.x) do not work, and there is no layer that
translates them: the messages and `plugin.json` changed. The app refuses such a package or bundle and says that
it was made for an older GameNode. Build the plugin again for messages 2.0.0.

## Why not gRPC or Protobuf

The earlier edition of GameNode Desktop was in Rust and connected plugins with gRPC and
Protobuf over local sockets and named pipes. The Blood edition uses one JSON message per line
on standard input and output instead.

This is a choice, not a limit of Blood:

- The app, the host and the SDK are Blood. Blood has `std.json` and pipes between programs, but
  the toolchain has no gRPC or Protobuf package. To use them, we would need a Protobuf compiler,
  generated code and an outside runtime. Blood can call C, so it can do this, but it would break
  the rule that our code is Blood.
- A plugin gets no address and no key. It holds the ends of two pipes, and nobody else can
  reach them. The system is the same on Windows and Linux.
- Any language can write a plugin without generated stubs. The cost is that a `.proto` file
  does not check the messages: the types are Blood structs with `std.Json`, and this guide is
  the reference. A question also has one answer, not a stream of messages.
- The earlier edition carried a `protoc` binary for its build. Its Go gRPC example was
  removed because it needed Go and `protoc` in CI.

## Start from an example

- `examples/plugins/shelf`: a provider that finds the games in a folder.
- `examples/plugins/diary`: an extension that counts sessions, with a settings form.

```sh
scripts/gnb test example.shelf
scripts/gnb plugin-test         # packs both, and runs them with the whole engine and a made-up account
```

A provider in Blood only has to give `scan`:

```blood
layer gn.plugin_sdk.Store.Shelf: gn.plugin_sdk.Store needs { gn.plugin_sdk.Link, std.sys.Fs } {
    fn scan(last: Map<str, Map<str, str>>) -> gn.plugin.ScanAnswer fails { gn.plugin.Fault } { games(gn.plugin_sdk.Link.context().roots) }
}
```

## Messages

Each message is one JSON object in one line of UTF-8, at most 16 MiB. Standard output has only messages.
Standard error is free, but the app does not keep it: use `log.write`.

```json
{"id":1,"method":"scan","params":{"last":{}}}
{"id":1,"result":{"records":[{"id":"tiny","name":"Tiny Quest","install_dir":"/games/tiny"}]}}
{"id":1,"error":{"code":"changed","message":"for the log"}}
```

Both sides ask and answer, and each side counts its own `id`. A message with a `method` and no `id` is an
event, and nobody answers it. A plugin may ask the app while it answers a question. When the standard input
closes, the program must end; the app stops it about two seconds later.

The first message is the event `start`. Its `params`:

| Field | Contents |
|---|---|
| `api` | The version of the messages of the app, now `2.0.0` |
| `app_version`, `plugin_id`, `os`, `locale` (`en` or `pt-BR`) | |
| `home` | The folder of the user |
| `roots` | The places of `provider.roots` on this computer; some may not exist |
| `granted` | The permissions that the user gave |

### Questions to a provider

| Method | `params` | `result` |
|---|---|---|
| `scan` | `last`: the `fields` of the games found before, by id | `records`, `root`, `folders`, `keep` |
| `session` | `credential`: from the sign-in window or the last session | `id`, `name`, `token`, `credential` |
| `owned`, `shared` | `session` | `games`: `id`, `name`, `fields` |
| `counters` | `session`, or null while no account is connected | `counters`: `id`, `seconds`, and `last_played` and `first_played` (Unix seconds) when the store tells them |
| `achievements` | `session`, `id`, `locale` | `known`, `achievements` |
| `achievements.list` | `id`, `locale` | `known`, `achievements`; see [Public achievements](#public-achievements) |
| `launch.get` | `id` | `variables`, `wrapper`, `windows`; see [Launch changes](#launch-changes) |
| `launch.set` | `id`, `variables`, `wrapper` | `{}` |
| `sign_out` | `session` | |

An achievement has `id` (its code), `name`, `description`, `hidden`, `icon`, `icon_gray`, `unlocked`, `unlocked_at`
and `global_centi` (hundredths of a percent: 1234 is 12.34%).

#### Public achievements

`achievements.list` gives the achievements that the store publishes for one game id, without a sign-in: the
question carries only `id` and `locale` (`en` or `pt-BR`), and the answer has `known` and `achievements`. The answer
carries no unlock, and no account, file name or path goes into the question. A provider with `achievements.read`
may answer it; one that does not answer it refuses with `unsupported`, and its other questions work as before. An
id that the store does not know, or a store that publishes no list, gives `"known": false` and no achievements,
which is not a failure. Names, descriptions, hidden flags, icons and rarity come from the list; `unlocked` is
always false there.

A scan that could read only a part of its sources may name in `keep` the ids of the games that it could not read. The app leaves
the stored entries of those ids unchanged, while the records that came keep their usual effect. Without `keep`, the app acts as before.

Only `scan` is open to all; the others need permissions that only plugins of the app can have. The app asks a
store for its installed games only while the plugin has the permission `library.discovery`. Without it, the store
behaves like one that is stopped: it leaves the list of stores, a scan that is still running changes nothing, and the
games that were saved stay in the database. When the user gives the permission again, the app scans the store. A
provider that does not name `library.discovery` is not scanned.

A record may have a `target`: a program inside the game folder (`root`, `path`, `arguments`, `working_directory`). The
app asks the user before it starts such a program for the first time.
A record may also have `size_bytes`: the room that the game takes on the disk, as the files of the store say it.
Leave it out when the store does not know; a plugin does not add up the files of a folder.

`install_dir` must be the real folder of the game when the app has to find the process by it: for each record without an
`executable`, except on Linux when the store has `process_rules`. The system reports a program with its real path, so a link
or a junction in `install_dir` hides the running game. In Blood, `gn.plugin_sdk` has three functions for this, which need
`std.sys.Fs`:

| Function | Result |
|---|---|
| `real_folder(path)` | The path of the folder with every link followed; "" when there is no such folder, also for a broken link or a loop |
| `real_file(path)` | The same for a file |
| `wine_prefix(path)` | The same for a prefix of Wine; "" when it has no `drive_c` |

Use `real_folder` also to ask whether a folder of the store is there: `std.sys.Fs.stat` tells about the link itself, so
a linked folder looks like something else. Keep the path of the store in a `target`, because the app asks the user again
when the target changes.

A record is an installed game. A store without the permission `library.catalog` may also give the games that the
user has and did not install: `"installed": false, "owned": true`. The app ignores `owned` for other stores.

The `fields` of a record are texts of the plugin, and the app keeps them. Three names have a meaning for all stores:

| Field | Meaning |
|---|---|
| `executable` | The full path of the one program of the game. Use it when `install_dir` also has programs of others, such as `/usr/bin` |
| `local_only` | `true`: the play time that the app measures for this game stays on this computer, because GameNode gets it in another way |
| `wine_prefix` | Only on Linux: the full path of the prefix of Wine or Proton of this game, the folder that has `drive_c`. The app finds, copies and restores the saves of the game there, and a program that runs in it counts as the running game when saves are restored. Leave it out for a game for Linux, and when the prefix is not made yet. The app ignores a relative path and a folder without `drive_c` |

Without `executable`, the app counts play time while any program below `install_dir` runs. With it, only that program
counts, and the programs that it starts. The path must be the one of the process: follow links, and name the program
that a start script becomes, not the script. Leave the text empty when that program is not known: then the app does
not count the play time of the game. `process_rules` come first on Linux.

The app sends the total that it measured to the user's GameNode profile only for a store without the permission
`playtime.counter`. With the permission, only the counter of the store goes there. A store whose play time GameNode
reads itself, without a counter in the plugin, marks each of its games with `local_only`, so that no time counts
twice. A launcher with the games of many stores marks only the games of such stores.

Error codes that the app explains to the user: `unreachable`, `rate_limited`, `server`, `expired`, `privacy`,
`changed`, `invalid_credential`, `shared_unavailable`. A provider does not stay open: the app starts it for a job
and closes it after the answer, which must come in five minutes.

### Questions to an extension

| Method | When |
|---|---|
| `event` with `name` and `data` | One of the `events` of the manifest: `app.started`, `game.started`, `game.stopped` (`data.key`), `library.changed`, `settings.changed` |
| `settings.form` | The user opens the settings; needs `configuration.declarative` |
| `configure` | The user opens the plugin's own window; needs `configuration.external` |
| `achievements.local` | The app reads the achievements of a DRM-free game; needs `achievements.local`; see [Local achievements](#local-achievements) |

#### Local achievements

An extension with the permission `achievements.local` reads the achievements that a DRM-free game records in its
files on this computer. Only an extension that comes with the app may have the permission. The question carries
no session:

| Field | Contents |
|---|---|
| `id` | The key of the game in the library |
| `root` | The folder of the game |
| `executable` | The program of the game, or empty |
| `places` | The folders of user data by role: `roaming`, `local`, `documents`, `public_documents`, `program_data`, `linux_data`. For a Windows game in a prefix they are below `drive_c`; a Linux game has only `linux_data` |
| `ids` | The store ids of the game: a list of `category` (the number of the store in GameNode) and `uid` (its id there) |
| `locale` | `en` or `pt-BR` |
| `last` | The files that the last answer named |

The answer has:

| Field | Contents |
|---|---|
| `known` | `false` when no file was found; this is not a failure |
| `category`, `uid` | The id that was used, also when no file was found; `category` is 0 and `uid` empty when no id is known |
| `complete` | `true` when the files hold the full list, with names and descriptions |
| `files` | The files that this answer used |
| `places` | The full path of every folder or file where the game may keep achievements, and saves that go through the same program: at most 128, also when nothing is there yet. A part `*` is any one folder. The app adds them, with everything in them, to the copies of the saves |
| `achievements` | The rows, in the form of an achievement; `name` is the code when the files have no name. A file can have only the CRC-32 of the code: `id` is then `crc32:` and eight hexadecimal digits, and the app finds the code in the list of the store |

The error `try_again` means that a file is not complete, because the game writes it now. The app keeps what it has and asks again a minute later.

A row from the files carries `unlocked`, `unlocked_at` and, when the files have them, `name`, `description`,
`hidden`, `icon` and `icon_gray`. `icon` and `icon_gray` may be an address of the store or a file inside the folder
of the game. Two files of one game are joined: an achievement is unlocked when one file says so, with the earliest
time that is known.

The app opens an extension for an event and closes it after the answer. An event has two minutes, a form one. With `"resident": true` it stays open,
and an event comes as `{"method":"game.stopped","params":{"key":"…"}}`, without an `id`. An
extension that ends three times in ten minutes is stopped until the user starts it again. A stopped extension (after
repeated ends, a failed start, or changed files) gets no events: events that come then are dropped. They arrive again
after the user stops and starts the extension.

A form is `{"fields":[…]}` with at most 64 fields: `key`, `label`, `help`, `type` (`text`, `toggle`, `number`,
`choice`), `options` (`value`, `label`) and `value`. The app draws it and keeps the values, which
`settings.get` gives as `{"values":{…}}`, all as text.

### What a plugin may ask of the app

A `key` is a game of the library, such as `example-shelf:tiny`. "Asks" means that the user must agree in the
app; the plugin waits up to four minutes.

| Permission | Methods |
|---|---|
| none | `context.get`, `settings.get`, `log.write` (`message`; 60 a minute) |
| `storage.private` | `storage.get`, `storage.put` (`key`, `value`), `storage.delete`, `storage.list`, `storage.clear`: 256 values of 1 MiB. A key without a value, or with a broken file, gives `null` |
| `network.fetch` | `network.fetch` (`method`, `url`, `headers`, `body` or `body_base64`): only the origins in `scope.origins` |
| `notifications.publish` | `notifications.publish` (`title`, `body`; 5 a minute): a message inside the app |
| `data.publish` | `data.publish` (`kind`, `value`), `data.remove` |
| `data.read` | `data.list`, `data.get` (`kind`, `plugin`) |
| `library.read` | `library.list` (`offset`, `limit`), `library.get`, `artwork.get`: the cover in base64 |
| `library.write` | `library.rename` (`key`, `name`; an empty name takes it back), `library.hide` (`keys`, `hidden`) |
| `favorites.read`, `favorites.write` | `favorites.list`; `favorites.set` (`keys`, `favorite`) |
| `matching.search`, `matching.write` | `matching.search` (`query`); `matching.assign` (`key`, `game_id`): never over a choice of the user |
| `artwork.write` | `artwork.set` (`key`, `base64`): JPEG or PNG, only for DRM-free games |
| `game.launch`, `game.install` | `games.launch`, `games.running`; `games.install` |
| `game.custom_launch` | `runtimes.request` (asks for a program), `runtimes.list`, `runtimes.remove`; `launches.propose` (`key`, `runtime`, `arguments`; asks), `launches.list`, `launches.remove` |
| `files.read` | `files.request` (asks for a folder), `files.places`, `files.list`, `files.read` (`place`, `path`): 8 MiB a file |
| `files.write`, `files.delete` | `files.write` (`text` or `base64`); `files.delete` |
| `backups.read`, `backups.create`, `backups.restore` | `backups.list`; `backups.create`; `backups.restore` (asks) |
| `saves.write` | `saves.set` (`key`, `place`) |
| `tools.read`, `tools.write` | `tools.list`; `tools.apply`, `tools.remove` (asks): the app opens its own window for the tool |

The permission `achievements.local` is for the app's question to an extension. It is not in the table above: a
plugin has no call that needs it, and an extension asks the app for nothing with it. The app and the screens
keep the `native_access` of the extension in its manifest; reading files of a game needs `"files"`.

A plugin has without asking only the kinds of shared data that are its own id and one more part, such as
`com.example.shelf` for `com.example` or `com.example.shelf.games` for `com.example.shelf`. Every other kind,
also a deeper kind that starts with its id, needs the permission's `scope.kinds`. This holds for `data.publish`,
`data.remove`, `data.get` and `data.list`; the list shows only the kinds that the plugin may read.

`network.fetch` refuses addresses that are not public names, and checks each redirect again. It does not look
at the address that a name leads to.

Error codes of the app: `permission_denied`, `bad_params`, `not_found`, `unsupported`, `too_large`, `full`,
`storage`, `network`, `rate_limited`, `account`, `chosen_by_user`, `denied` (the user said no), `slow`, `stopped`.

Tools work only on Windows. A plugin that asks for
them on another system receives `unsupported`.

The Epic Games plugin names a Windows and a Linux target. On Linux it finds the games of the native Epic Games Launcher,
and the account works as on Windows. The GOG plugin names a Windows target only, so it is not loaded on Linux: GOG has no
program for Linux that could install or start a game.

The Xbox plugin also names a Windows target only. It finds the installed games of the Xbox app and has no sign-in. It
looks in the folder that `.GamingRoot` names on each fixed disk, and in `XboxGames`. A Store app that is only in
`WindowsApps` is not found. The name is that of `MicrosoftGame.config`, then that of `appxmanifest.xml`. When both are
only references (`ms-resource:`), the plugin uses the name of the folder of the game. All its games have `local_only`,
because the Xbox connection of GameNode reads their play time.

## `plugin.json`

See the examples for complete files. An unknown field is an error.

| Field | Contents |
|---|---|
| `schema` | `1` |
| `id` | Such as `com.example.shelf`; `org.gamenode` and every id below it are reserved |
| `kind` | `provider` or `extension` |
| `provider_id` | Only a provider: the first part of its game keys. `manual`, `drm-free` and `emulated` belong to the app |
| `name`, `version`, `description` | The version has three numbers |
| `api` | `min` and `max` version of the messages |
| `targets` | `os`, `arch`, `abi`, `entrypoint`, and `requires` with the minimum Windows build, libc or distribution |
| `publisher` | `name`, `key_id`, `public_key` |
| `license` | `expression` and `files`; at least one file |
| `permissions` | `id`, `reason`, `required`, `impact_if_disabled`, `scope` (`origins`, `kinds`) |
| `native_access` | What the program uses without the app: `files`, `network`, `process`, `registry`, `dbus` |
| `provider` | `icon`, `roots` (see below), `exclude_ids`, `protected_ids` |
| `resident`, `events`, `configuration` | Only an extension |
| `source_url`, `update_url` | https addresses |

Versions are ordered by Semantic Versioning: the three numbers by value, then the pre-release part after `-`.
Its identifiers are compared one by one: numbers by value (any length), a number before text, text by its bytes,
and fewer parts before more. A pre-release is before its release, and build metadata after `+` does not count.
Identifiers without a dot are compared as text, so `1.0.0-beta10` is older than `1.0.0-beta9`.

A place in `roots` has a `path`, or a `registry` key with a `value`. A path can start with `~` or have `%NAME%`, such as
`%ProgramData%`. On Windows, `%FixedDrives%` gives one place for each disk that is fixed in the computer:
`%FixedDrives%\` becomes `C:\`, `D:\` and so on. Removable, network and CD drives are left out, because they can hold a
scan.

`exclude_ids` names ids that are no games. The app leaves them out of the list of the account and out of each scan. An
entry that an earlier scan made for such an id is not installed after the next scan, and its sessions stay. The plugin of
the Linux packages uses it for the packages of Steam, Heroic, Lutris and GameNode Desktop itself, whose desktop entries have the
category Game.

Only the plugins that come with the app may have a sign-in window (`login`), store addresses (`launch`,
`install`, `uninstall`, `details`, `achievements_page`), `icon_hosts`, `playtime`, `compat_folders`, `launch_options`, `launch_changes`, the permission `achievements.local`, or these fields of `provider`. All of them
are optional.

`launch`, `install`, `uninstall` and `details` are addresses with `{id}` for the id of the game. They can also name a
field of the record, such as `{application}`. Each value has only letters, digits, `-`, `_` and `.`, and at most 200
characters. With another value, or without the field, the address does not open.

| Field | Type | Contents |
|---|---|---|
| `category` | number | The number of the store in GameNode's list of external games |
| `uid_field` | text | The name in a record's `fields` that has the id for `category`. Without it, the app uses the `id` of the game |
| `category_field` | text | For a launcher with the games of more than one store, instead of `category`: the name in a record's `fields` that has the number, with at most 6 digits. Needs `uid_field`. A game without the two values is not matched by itself; the suggestions and the match dialog look for its title. The counters, the achievements and `save_list` do not use it |
| `shared_label` | text | The name of the games that others share with the account, such as `Steam Family`. With it, the app asks for `shared` |
| `save_list` | text, empty by default | The part of the public list of save folders that has the ids of this store, such as `steam`. Needs `category`; at most 48 small letters, digits, `-` and `_` |
| `captures` | text, empty by default | Where the store keeps pictures of the screen, below its own folder, such as `shots/*/{id}`. `*` is any folder and `{id}` is the game. The session recap and the diary of the game show them |
| `compat_folders` | list of objects | Folders with Linux compatibility tools: `path` and `install` (false by default). A relative path is below each root of the store, or it is absolute, or it starts with `~/`. It has no `..`, and there are at most 16. `install` says that the app may add and remove versions there. Only plugins of the app may have it |
| `launch_options` | text, empty by default | How the launch options of a game take variables on Linux, with `{variables}` at their place, such as `{variables} %command%`. The window of the game tools shows it for the user to copy. Without it, the window shows only the variable. Only plugins of the app may have it |
| `launch_changes` | `true` or `false`, `false` by default | The plugin answers `launch.get` and `launch.set`. Only plugins of the app may have it |
| `process_rules` | object | How the processes of a game tell its id on Linux; see below |

### Launch changes

With `launch_changes`, the app can put variables and a wrapper into the start of one game in the store. The app asks only
after the user opens the window of that game or chooses a button there, never at a scan.

| Field | Contents |
|---|---|
| `variables` | A list of pairs, such as `[["NAME", "value"]]`. At most 16; a name is `[A-Za-z_][A-Za-z0-9_]*`, and a value has at most 1,000 characters |
| `wrapper` | One word of letters, digits, `.`, `_` and `-` that stands before the program, or empty |
| `windows` | In the answer of `launch.get`: whether the game is a Windows program, or `null` when the store does not know |

`launch.get` answers only with what the app put there, and with two empty values when there is nothing. `launch.set` takes
the place of what the app put there before and keeps everything of the user; two empty values remove it. When a plugin
cannot make a change, it changes nothing and answers with one of these codes:

| Code | Meaning |
|---|---|
| `client_running` | The store must be closed first |
| `conflict` | The start has settings of the user that do the same |
| `sandboxed` | The store is a Flatpak |
| `unreadable` | The plugin cannot read or safely change the file of the store |
| `not_found` | The store does not have the game |
| `unsupported` | The store cannot take this change |

### `process_rules`

With these rules, the app knows a running game on Linux only by the id or the name that its processes carry.
Windows ignores them. The app looks at a process when `programs` or `paths` names it. The first valid value wins,
in the order `variables`, `path_variables`, `argument`, `name_variables`. The app uses the rules of a store only
while a game of that store is installed.

| Field | Default | Contents |
|---|---|---|
| `programs` | `[]` | Exact file names of programs, without `/` |
| `paths` | `[]` | Parts of the full path of a program |
| `variables` | `[]` | Environment variables whose value is the id |
| `path_variables` | `[]` | Environment variables with a folder whose last part is the id |
| `argument_marker`, `argument` | empty | Both or none. When `argument_marker` is an argument of the process, the id is the rest of the argument that starts with `argument` |
| `digits` | `0` | An id is a number with at most this many digits, up to 20. `0` also allows letters, `-`, `_` and `.` |
| `name_variables` | `[]` | Environment variables whose value is the `name` of the game in its record, for a launcher that does not give an id. When two games have the same name, the app takes one of them |
| `priority` | `0` | Up to 100. When the rules of two stores find a game in one process, the higher number wins |

The rules need at least one of `programs` and `paths`, and at least one of `variables`, `path_variables`,
`argument` and `name_variables`. Each list has at most 16 values. `packages/plugin_steam/plugin.json` is a complete
example.

### Heroic and Lutris

| | Heroic | Lutris |
|---|---|---|
| Files | The lists of installed games and of each library, never the files with sign-ins | A private copy of `pga.db`, which the plugin deletes after the scan |
| Places | The usual package and the Flatpak, together: for a game in both, the best record (below) | The first place that has a database |
| Games | Epic, GOG, Amazon and added games; also the ones that are not installed | Installed games, without the ones that Steam starts |
| Process | `HEROIC_APP_NAME` | `GAME_NAME`, from Lutris 0.5.17. `LUTRIS_GAME_UUID` is another number at each start |

Both start Windows games with the tools of Proton, which put a Steam number in the same processes. For a game
that is also on Steam, it can be the real number of the Steam copy. So their rules have a higher `priority` than
the ones of Steam, and `"paths": ["/"]`: a native game can be in any folder. The app then reads the environment of
each process of the user, and keeps only the value of the named variable.

Heroic reads each place on its own. For a game in more than one place it keeps the whole record of one place: an
installed game whose folder is there, or that has no folder; then an installed game whose folder is gone; then a game
that is only in a library. Between equal records the first place in `roots` wins.

The launch address of Heroic needs version 2.16 or newer. The two plugins send no play time of the launcher: the app
measures the sessions itself. These totals go to the GameNode profile only when nothing else brings the time there:
Heroic sends the time of Epic and GOG games to these stores, where GameNode reads it, so only Amazon and added games
go. From Lutris go native, Wine, Flatpak, DOSBox and ScummVM games, but not the ones of Steam, GOG, Epic,
Battle.net or a store that the plugin does not know, and not a game with the same name as one of those. A game that
is in Heroic and in Lutris is one game in GameNode with two entries.

## What the permissions do and do not do

They limit what a plugin asks **of the app**. The plugin is a normal program of the user: the system does not
stop it from using files or the network directly. The app says so before the installation, with
`native_access` and the fingerprint of the publisher.

- Plugins of others run only while a GameNode account is signed in. Permissions, folders and private data
  belong to that account.
- Before each start the app compares the files with the ones that were installed. If one changed, the plugin
  does not start.
- The app gives a provider only the sign-in of its own store. No plugin gets the GameNode session.

The signature check uses Blood's own Ed25519, which had no independent audit.

## Pack, sign and update

```sh
scripts/gnb build gn.plugin_tool -o gnplugin
./gnplugin keygen key.json                              # once; keep it secret and keep a copy
./gnplugin pack FOLDER shelf.gnplugin --key key.json
./gnplugin verify shelf.gnplugin
./gnplugin bundle pair.gnbundle --key key.json --id com.example.pair --name Pair --version 1.0.0 A.gnplugin B.gnplugin
./gnplugin index updates.json --key key.json --sequence 1 https://example.com/shelf-1.0.0.gnplugin=shelf.gnplugin
```

`FOLDER` has `plugin.json`, the license files and the programs at their `entrypoint`. Put the public key that
`keygen` shows in `publisher.public_key`. A key made with `--development` marks its packages as tests, and the
app shows that.

An update must have the same publisher key; a lost key means a new plugin. Put `updates.json` at `update_url`
and raise `--sequence` each time. The list ends after `--days` (90). The user installs a file in
Settings › Plugins, looks for updates there, and can go back to the version before. The id of a bundle has the same
rule as a package: `org.gamenode` and every id below it are reserved.

## A plugin that comes with the app

Make `packages/plugin_NAME` with a `plugin.json` that has an `org.gamenode.` id and the entrypoint
`gamenode-plugin-NAME`. `scripts/gnb stage` finds, builds and packs it; the app and the screens need no change.
