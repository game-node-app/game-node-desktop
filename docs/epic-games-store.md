# Epic Games Store

The official Epic plugin (`packages/plugin_epic`) is a provider: it discovers installed games, signs
in to the Epic account, syncs the owned catalogue and reads Epic play time. On Windows it reads the
launcher's `Manifests/*.item` files. The native Linux launcher stores its games differently, as
recorded below.

## Reference environment

Observed on 2026-12-23 (local time, UTC-3) on Arch Linux rolling, with the native Epic Games Launcher AppImage
`0.139.0+g4a988bb` and Torchlight II installed:

| Item | Value |
|---|---|
| Launcher | `~/Downloads/EpicGamesLauncher-x86_64.appimage` |
| AppImage mount | `/tmp/.mount_EpicGaLbBbkj` (read-only, temporary) |
| Launcher data | `~/.local/share/com.epicgames.eglv2` |
| Launcher cache | `~/.cache/com.epicgames.eglv2` |
| Game | Torchlight II |
| Install folder | `/data/games/epic/Torchlight2` (another disk than the home folder) |
| Build | `1.27.0.0-Windows-55809_202612111523` |

The launcher is a native program (`eglv2`, Rust with a WebView), not the Windows launcher under
Wine. Installed games are Windows builds and run through a Proton runtime that the launcher owns.

## Files that describe an installation

### `installations.jsonl`

`~/.local/share/com.epicgames.eglv2/installations.jsonl` is the current source for installed games.
It is a JSONL log; the **last record for one `installationId` is its state**. The launcher adds records
and also writes the whole file again: after a later start the header had a new `writtenAt` and
`entries: 2`. So a reader must not keep a position in the file. A missing
file or launcher is an empty successful scan. The first line is a header without an `installationId`:
`{"version":1,"writtenAt":"…","entries":0}`. The fields of one installation record:

| Field | Meaning |
|---|---|
| `installationId` | The launcher's id for this installation, also the `.egstore` manifest name |
| `complete` | `true` only after the download and assembly finished |
| `dir` | Absolute install folder |
| `namespace`, `itemId`, `artifactId` | The three Epic ids; `artifactId` was equal to the `appName` of the account for the three games that were compared, also for a readable one |
| `parentInstallationId` | Only for an add-on: the `installationId` of its game |
| `platform` | `Windows` for a game build, even on Linux |
| `launchExecutable` | The program inside the folder, for example `Torchlight2.exe` |
| `version`, `tags`, `sidecar` | Build version and launcher bookkeeping |
| `writtenAt` | When this record was appended |

Torchlight II had `installationId C9AFF4858403C9AD0862A1C1279080DC`, namespace
`8432511ef63b489b843d21ff486a0355`, item `6e797b10bc2d4bbb808d14655a30afa1`, artifact
`8e425d507bd6473dbb927f0fea8ef4f6`, `complete: true` and `launchExecutable: Torchlight2.exe`.

### The install folder

Inside the install folder, `.egstore/<installationId>.manifest` is the binary build manifest (about
177 KB for Torchlight II). It is written when the install completes. `.egstore` is launcher-owned;
the plugin only needs its presence to confirm that the folder belongs to the installation, and it
does not need to parse the binary manifest to discover games.

### Manifest summary

`~/.local/share/com.epicgames.eglv2/cache/manifest-summaries/<installationId>.json` is a compact
summary of the manifest: `formatVersion` (3), `buildVersion`, `manifestBytes`, `manifestSha1`,
`fileCount`, `installSize` and `downloadSize`. It does not name the app or its folder, so it is not
a discovery source by itself.

### Display name and catalogue facts

The installation record has no display name or categories. They come from the account catalogue at
`~/.local/share/com.epicgames.eglv2/cache/prod/account/<account>/library-cache.json` (and the public
catalogue cache). For Torchlight II that file gives `title: "Torchlight II"`, the same `appId` triple
and the genre/feature tags. The plugin takes the names from the Epic API and keeps them in its private
storage for the next scan, because the app does not take the name of an installed game from the
catalogue. Without a kept name it reads the title from this cache, and then uses the name of the
install folder. The folder can have an internal name: Prison Architect is in `eurekaPublic`.

`settings/app-settings.json` holds the default install folder (`~/Games` in the reference
run) and launcher preferences. It is **not** the list of installed games; the reference game was on
another volume. `settings/game-settings.json` was empty (`games: {}`) despite the installed game.

## Proton and the game prefix

The launcher manages its own Proton under:

```text
~/.local/share/com.epicgames.eglv2/compat/runtime/<runtime>/
~/.local/share/com.epicgames.eglv2/compat/compatdata/<artifactId>/pfx/
```

In the reference run the runtime was `GE-Proton11-14` (about 1.6 GB, from the GloriousEggroll
release of 598 620 532 bytes). `compat/runtime/pin-cache.json` still named `GE-Proton10-34`, while
the launcher's built-in pin kept `GE-Proton11-14`. The Torchlight II prefix was
`compat/compatdata/8e425d507bd6473dbb927f0fea8ef4f6/pfx` (about 300 MB), its `version` file said
`11.0-100`, and `config_info` pointed at the `GE-Proton11-14` runtime and its `default_pfx`.

The prefix exists only after the first launch. Before it, the launcher logs
`Proton prefix not built yet`. This Proton is separate from Steam's and from the system; the Epic
plugin and GameNode must not manage or edit it. The launcher runs the game, and GameNode only hands
over the launch URI.

## Launch and Install on Linux

The desktop shortcut uses the reviewed URI directly:

```text
com.epicgames.launcher://apps/<namespace>:<itemId>:<artifactId>?action=launch
```

On the reference machine `xdg-mime query default x-scheme-handler/com.epicgames.launcher` returned
empty: the AppImage is not registered as the desktop handler, and the shortcut works because its
`Exec` calls the AppImage with that URI. A Play or Install request through the URI handler therefore
fails unless the user integrates the AppImage (AppImageLauncher or a manual desktop entry). The
plugin must not spawn the AppImage, Wine/Proton or an arbitrary executable to work around it.

### Repairing the handler

The provider declares a Linux AppImage launcher in its manifest (`linux_appimage` with `scheme`,
`process`, `name` and `icon`), so the core stays store-agnostic. GameNode:

- suggests the AppImage by its executable base name (`EpicGamesLauncher` and `.appimage`): the exact path from
  `/proc/<pid>/exe` when it is running, otherwise an existing desktop entry's `Exec`, otherwise a matching file
  directly in the user's home, Downloads, Applications, AppImages, Desktop, `.local/bin`, `bin` or Games folder;
  the path must exist and be executable, and the user confirms before anything is registered;
- treats a missing handler, or a desktop `Exec` that does not name that AppImage, as not correctly
  installed;
- shows the suggested path in a warning when Play or Install would fail, with a confirmation to
  configure the handler. One click registers the handler and retries the action, which starts the
  launcher with the game address; the Epic Games Launcher does not need to be open beforehand;
- on confirmation, writes `$XDG_DATA_HOME/applications/gamenode-epic.desktop` (or
  `~/.local/share/applications/gamenode-epic.desktop`) with `Exec="<appimage>" %u`,
  `MimeType=x-scheme-handler/com.epicgames.launcher;` and the launcher name and icon, registers it
  with `xdg-mime default`, revalidates and retries the launch;
- never spawns the AppImage, Wine/Proton or an arbitrary executable, and changes nothing on cancel.
  When a handler exists but points elsewhere, the warning also lets the user open the address with
  that handler.

The scheme check comes before the address is opened, because the app cannot see a missing handler from
`xdg-open` alone. The launcher runs from `/tmp/.mount_*`; that path is never registered. Without a
running AppImage, Play or Install fails with `NoHandler` and shows guidance to install or integrate the
launcher. The launch itself starts `xdg-open` in its own session and waits at most five seconds, so a
store that starts from closed does not hold the action or GameNode's session.

### Launcher open, in the tray or closed

On 2026-12-25 the short address `com.epicgames.launcher://apps/<artifactId>?action=launch`, given to the
AppImage, started Prison Architect in each of these states:

- **window closed, icon in the tray:** the new process ended soon, and the game started;
- **closed from the tray:** the new process became the launcher, restored its session and started the game
  about one second later, without a click.

In the second state the launcher stays a child of the program that started it. `Ctrl+C` in that terminal ended
the launcher, and the game went on. A game therefore must not count as ended because the launcher ended.

The short address with `action=install` and the readable id `Blobfish` opened the launcher's own window to
install Into the Breach, with the folder and the sizes. Nothing is installed before the user confirms there.

The launcher itself comes from <https://store.epicgames.com/download>.

This reuses the same `xdg-mime` shape that `gn.os.claim_scheme` uses for GameNode's own sign-in
scheme, with a separate `gamenode-epic.desktop` entry.

## Difference from the Windows adapter

| | Windows | Linux (native launcher) |
|---|---|---|
| Installed games | `Manifests/*.item` JSON under the registry/`ProgramData` root | `installations.jsonl`, last record per `installationId` |
| Complete flag | `bIsIncompleteInstall` | `complete` |
| App id | `app_name` | `artifactId` |
| Name | `display_name` in the item | the names kept from the Epic API, `library-cache.json`, or the install folder |
| Categories | `app_categories` in the item | account catalogue tags |
| Launch | `com.epicgames.launcher://...` | same URI, but no handler registered by the plain AppImage |
| Proton | Windows launcher/Proton tool | launcher-owned `compat/runtime/<runtime>` and `compat/compatdata/<artifactId>/pfx` |

The Linux scan must therefore use a different adapter, not only different roots: the record shape
and the identity source change. A game build carries `platform: "Windows"` on Linux.

## Detecting a running game and its elapsed time

The reference run launched Torchlight II through the launcher. The process tree was:

```text
python3 .../compat/runtime/GE-Proton11-14/proton waitforexitandrun .../Torchlight2.exe ...
└─ wine-preloader (the `exe` of the game process)
   ├─ wineserver
   ├─ winedevice.exe
   └─ ... Torchlight2.exe -eglv2 -epicapp=8e425d507bd6473dbb927f0fea8ef4f6 ...
```

The game process `exe` resolves to `.../GE-Proton11-14/files/lib/wine/i386-unix/wine-preloader`,
not to `Torchlight2.exe`; its `cwd` is the install folder. The Epic app id is the `-epicapp=`
argument, and the environment also names the compatibility prefix:

```text
STEAM_COMPAT_DATA_PATH=~/.local/share/com.epicgames.eglv2/compat/compatdata/8e425d507bd6473dbb927f0fea8ef4f6
WINEPREFIX=.../compat/compatdata/8e425d507bd6473dbb927f0fea8ef4f6/pfx/
```

A second run on 2026-12-25 with Prison Architect gave:

| Process | `exe` | `STEAM_COMPAT_DATA_PATH` |
|---|---|---|
| The launcher | `/tmp/.mount_*/usr/bin/EpicGamesLauncher`, and a second process with the path of the AppImage file | none |
| The wrapper `proton waitforexitandrun` | `/usr/bin/python3.14` | the id of the game |
| `wineserver`, the services of Wine, the launcher of Paradox, the game | below `compat/runtime/GE-Proton11-14/files/` | the id of the game |

The parent of the Wine processes was the user's `systemd`, not the wrapper. No process had a Steam
number. The game started six seconds before the launcher of Paradox ended, so one session covers both.
All processes ended within one second of the game.

The host compares the real executable of a process, and the wrapper `proton` is a Python script, so its
executable is the Python of the system. The processes of Wine are below the launcher's `compat/runtime`
and have `STEAM_COMPAT_DATA_PATH`, whose last folder is the `artifactId`. The existing
`provider.process_rules` can use that:

| Rule field | Value |
|---|---|
| `paths` | `/com.epicgames.eglv2/compat/runtime/` |
| `path_variables` | `STEAM_COMPAT_DATA_PATH` |
| `digits` | `0`, because the id has letters |
| `priority` | `10`, before the rules of Steam, because Proton can put a Steam number in the same processes |

`-epicapp=` cannot be used as `argument`: that field needs a marker in the same command line, and
`waitforexitandrun` is only in the one of the Python wrapper.

The engine starts the session at the earliest process that it attributes to the game. The reference run
had `proton` at 23:25:40 and the game at 23:25:44, so a session starts a few seconds after the wrapper.
Epic's counter API provides the stored total, not the live session.

### Epic's own time can be too short

The launcher counts the time of the `proton` program that it started. The log of the launcher shows it
(`Launch.SessionEnded`, `Playtime.Published`):

| Game | Counted by the launcher |
|---|---|
| Torchlight II, 2026-12-24 | 25 min 14 s |
| Prison Architect, four starts on 2026-12-25 | 6 to 7 s each |

Prison Architect starts the launcher of Paradox and its first program ends after some seconds. The launcher then
sends these seconds as the play time, although the game goes on. The process rule above sees the whole time.
Epic's total can therefore be too short for a game with a launcher of its publisher; the measured sessions stay on
this computer and are shown and sent when the play-time preference is Internal. The preference Store keeps Epic's
counter for every game.

There is no fallback: the host does not read the `cwd` of a process, and a store with process rules is
known only by the id. A process without the variable is not guessed.

## Discovery rules for the Linux adapter

- Read the last record per `installationId`; accept only `complete == true` and an existing `dir`.
- Keep `epic:<artifactId>` as the stable id and project `namespace` and `itemId` as catalogue fields.
- Accept the header with `version` 1, and ignore a last line that is still being written.
- Take the display name from the kept names of the Epic API, then from `library-cache.json`, then from
  the install folder.
- Missing launcher or `installations.jsonl` is an empty successful scan; an unreadable or unknown
  layout fails only the Epic provider and preserves its previous records; never guess a game from an
  arbitrary folder.
- Do not read `auth/`, `localstorage/`, cookies, tokens or other private WebView state.
- Bounds: at most 8 MiB and 10 000 records from `installations.jsonl`, and at most 4 096 bytes for a
  path. These limits are proposed, not measured.

## Readable ids, add-ons and native builds

Checked on 2026-12-25 with an account of 222 entries:

- **Readable id.** Into the Breach was recorded with `artifactId` `Blobfish`, which is the `appName` of the account.
  Three installed games are checked now, and both ids are equal in all of them.
- **Native builds.** The launcher has a list of the platform of each game (`platform-availability-cache.json`). All
  222 entries say `Windows`, also for Prison Architect and Darkest Dungeon, which have a Linux build on Steam.
- **Add-ons.** 14 entries belong to another game: the catalogue names it in `mainGameItem`. Only 6 of them have the
  category `addons`; the other 8 have `games`, such as the add-ons of The Outer Worlds. The category alone is
  therefore not enough. The plugin already leaves out every entry with a `mainGameItem`. The launcher's
  `library-cache.json` has all entries as `APPLICATION` and does not tell them apart.
- **Installed add-on.** Darkest Dungeon was installed with The Musketeer. The add-on has a record of its own, with its
  own `installationId` and `artifactId`, `complete: true`, an empty `launchExecutable` and the **same `dir`** as the
  game. Its `parentInstallationId` is the `installationId` of the game. No game had this field, so it tells an add-on
  without an account.
- **Proton folder of a readable id.** The launcher started Into the Breach with the prefix
  `compat/compatdata/Blobfish/pfx`, so the last folder of `STEAM_COMPAT_DATA_PATH` should be the readable id. This
  comes from the log of the launcher and the folder; the variable of the running process was not read. The launcher
  counted 62 seconds for a run of 61, so its time is right for a game without a second launcher.

## Not verified

The live “running for” timer was observed only as process start times during this spike. A complete
session (start, elapsed time, stop and play-time submission) and the exact Proton command beyond
the process table were not recorded. The short form
`com.epicgames.launcher://apps/<artifactId>?action=launch` was given to the AppImage directly, not through a
registered handler. Also open: how an uninstalled game is
recorded, the environment of a running game with a readable id, and native Linux builds,
which the launcher names as a build platform. The URI handler is absent on the reference machine.
