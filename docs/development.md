# Development

GameNode Desktop is written in [Blood](https://github.com/anomalyco/blood) 0.0.26. It runs on Windows and
Linux from the same source, in `packages/`.

## Scope

The app has account sign-in, the library with all its views, collections, search and command palette,
game details and artwork, catalog matching, playtime and sessions, a recap after a session, a diary for each game,
a summary of each month and year, captures that the user sends to the GameNode profile, achievements, sync,
DRM-free games and folder checks, save backups (also for games of the stores), saves in the cloud of the user, game tools, settings, notices, tray, and plugins.

Stores are plugins: separate programs that the app starts for a job. Steam, Epic Games, GOG (Windows),
the installed games of the Xbox app (Windows), and for Linux Heroic, Lutris and the packages of distributions come
with the app. [plugins.md](plugins.md) tells how they work and how to write one.

Only the GOG and Xbox plugins work only on Windows (their `plugin.json` names one target, `windows`). Game tools are for
Windows programs, on Linux too ([proton.md](proton.md#game-tools)). A tool is one value of `game_tools` in `packages/engine/toolrules.blood`: its
names, channels and limits are data, and no other code has the name of a tool.
DRM-free Windows games with Proton work only on Linux ([proton.md](proton.md)).

The overlay over a game is MangoHud on Linux ([proton.md](proton.md#mangohud)) and RTSS on Windows ([rtss.md](rtss.md)). Both use the same profiles, modes and
screens; `HudView.overlay` tells the screens which one the computer has. On Windows the engine writes one layout for the computer (`packages/engine/rtss.blood`,
`rtsswork.blood`), and only an elevated second start of GameNode writes in the folder of RTSS.

## Build and run

```sh
scripts/gnb deps                             # once; add --windows-sdk to build for Windows
scripts/gnb stage                            # dist/linux/GameNode
scripts/gnb stage --windows                  # dist/windows/GameNode
scripts/gnb stage --release --archive        # also the .AppImage, .deb and .rpm; with --windows, the .exe and the .msi
```

A release build takes about two minutes. Requirements: Blood 0.0.26 in `~/.blood`, Clang 16 or newer, and
on Linux the development files of GTK 3, WebKitGTK 4.1, libsoup 3, FreeType, HarfBuzz, Fontconfig,
Wayland, XCB and xkbcommon. The Windows build is a cross-build from Linux, and also needs `lld` and
`llvm-rc`. Downloads need `curl`; the SHA-256 of each file is checked before its use.

Only Ubuntu 26.04 x86-64 was used to build and run the Linux edition. The program needs the libraries
above at run time too, except that WebKitGTK is only for the store sign-in.

For Windows, `--archive` makes `dist/GameNode-Desktop-Setup-0.1.0.exe`: the program of `packages/setup` with the
folder of the app at its end. It installs for one user, closes an open copy, and puts its uninstaller in the
list of installed apps. `--quiet` asks nothing and `--dir FOLDER` takes another folder. `--update` is how the app updates
itself: no question, and the app opens again at the end. It is not signed without `GNB_SIGN`, so Windows SmartScreen
shows a warning for a downloaded copy. [releasing.md](releasing.md) tells how to make a release and its signatures.

The .msi beside it runs the same setup program (`packaging/windows/gamenode.wxs`). It needs `wixl` and `msibuild`.

For Linux, `--archive` makes `dist/GameNode-Desktop-x86_64.AppImage` with `mksquashfs`: the runtime of the AppImage project
(its SHA-256 is in `packages/devtool/packs.blood`) and the folder of the app behind it. While it runs, its files are in a
folder below `/tmp` that goes away at the end. So the restart, the update and the entry of the sign-in address use the path of the
AppImage itself (`gn.os.take_image`). The libraries of the system are not in it.

It also makes a .deb and a .rpm with nfpm (`packaging/linux/nfpm.yaml`). They put the same folder in `/opt/gamenode`, a link in
`/usr/bin/gamenode`, and the desktop entry and the icon in the folders of the system.

Uninstalling keeps the user's data. The `app.gamenode` sign-in address is
taken only while a sign-in runs, then given back to the program that had it. On Linux each copy has its own entry,
`gamenode-desktop-<id>.desktop` (the id comes from the path of the program or of its AppImage), in the `applications` folder of an absolute
`XDG_DATA_HOME` or of `~/.local/share`. When `xdg-mime` is missing, the
entry cannot be written, or another program keeps the address, the waiting window of the sign-in shows a warning, and the
sign-in goes on. A keyring without a default collection is asked to make one when a sign-in is saved; the keyring then asks the user
for its password, and reading a sign-in never makes a collection. A locked keyring asks for its password when a sign-in in it is read
at the start, or changed. The app does not wait for that: the secrets have a task of their own (`keep_task`), the library of the last account shows,
and the app can close.
Reading a sign-in waits for the password as long as the keyring runs, and at most two minutes once the app closes.
At the start of a session the app can come before the keyring,
and the bus cannot start every keyring. The engine then asks again for one minute for the sign-ins that it expects
(`packages/engine/keyring.blood`). The app knows only the standard name `org.freedesktop.secrets`, never a certain keyring.

### Install the Windows build from WSL

One task does the whole way, so nobody copies files by hand:

```sh
scripts/gnb install                            # build the release, install it, and open the app
scripts/gnb install --no-build                 # the setup program that is already in dist/
scripts/gnb install --no-open                  # install, but do not start the app
scripts/gnb install --dir 'D:\Games\GameNode'  # another folder; a path of Windows or of WSL
```

It puts the setup program in the temporary files of Windows, runs it with `--quiet`, and then reads
`assets/version.txt` of the installed copy: when the version is not the one of this source, it stops
with a message. It needs the Windows programs, which WSL gives to Linux. In Windows itself, start the
Setup.exe instead.

The app closes during the installation, so a recap of a session that the person has not opened yet is
lost. The library, the settings, the sessions and the save copies stay in `%LOCALAPPDATA%\GameNode Desktop`;
the setup program replaces only the files of the program.

| Variable | Use |
|---|---|
| `GAMENODE_SERVER_URL`, `GAMENODE_WEB_URL` | Another server. A bad address stops the program with a message |
| `GAMENODE_UPDATE_URL` | Another place of `update.json`, to test an update of the app on either channel |
| `GNB_GOOGLE_SECRET` | For `scripts/gnb stage`: the secret of the Google client, which goes into the package |
| `GAMENODE_GOOGLE_CLIENT` | The Google client for saves in the cloud, `id` or `id:secret` ([cloud-saves.md](cloud-saves.md)) |
| `GAMENODE_DATA_DIR` | Another data folder, with separate saved sign-ins |

Data is in `~/.local/share/gamenode` or `%LOCALAPPDATA%\GameNode Desktop`: one SQLite file,
covers, a daily log, and `copies` with copies of the SQLite file.

The app copies the database once a day, before a migration, before a restore, and when the user asks
(`packages/store/copies.blood`, `packages/engine/copies.blood`). The keeper copies the bytes while the file is closed, and a
copy gets its name only after `integrity_check`. For a daily copy and for one that the user asked for, that check runs
in another task, so that the database can be used again; the next copy and a restore wait for it. Without a copy there is no migration. The user goes back to a copy
in Settings > Backups or from the message about data that cannot be read; the app then starts itself again with
`--restart`. A file that could not be read stays beside the new one as `gamenode.sqlite3.old-<time>`; the app never
deletes it. A copy from before a restore stays for at least 30 days, so that the user can try several copies and
come back. The copies have no sign-ins, but they have the name and the e-mail address of the account.

## Check and test

Run Blood only through `scripts/gnb`, never at the repository root. It is a small shell script that builds and
starts `gn.dev` (`packages/devtool`), where all the tasks of the repository are. Each package is built in its
own copy of the sources, so that an error in one package does not stop work on another.

Each copy ("view") is in `~/.cache/gamenode-blood`. Its compiled objects are in the cache of Blood, in
`~/.cache/blood/v1/ws`. Blood 0.0.26 does not limit that folder. `scripts/gnb gc` removes the views of packages and
worktrees that are gone and their objects, the objects with no use for a week, and then the oldest objects above
20 GB (`--max-gb N`). It also removes each `.blood` that an older Blood left in a view. `--dry-run` only tells the
sizes. A worktree with its own views sets
`GNB_VIEWS=~/.cache/gamenode-blood/views-NAME`, where `NAME` is the name of the folder of the worktree.

```sh
scripts/gnb check gn.engine
scripts/gnb test gn.engine -k "<name>"       # fast inner loop for one test
scripts/gnb test gn.engine                   # full package suite once ready
scripts/gnb build gn.demo --dev              # every screen with fictional data
scripts/gnb plugin-test                      # the engine with real plugin programs, a made-up account and a lost connection
```

When running multiple agents or parallel builds on one machine, cap Blood's per-process worker count
with `BLOOD_JOBS` (for example `BLOOD_JOBS=4`), isolate each linked worktree with its own
`GNB_VIEWS`, and periodically run `scripts/gnb gc` (and `blood cache prune --max-gb 5` for shared
objects) to keep `~/.cache/blood` bounded.

Packages that link the UI need `LD_LIBRARY_PATH=$PWD/dist/dev/lib` for their tests. `blood test` cannot
run on Windows; `gn.fieldlab` is a program that checks the Windows services there, and
`scripts/gnb plugin-test --windows` makes the plugin check for a run there.

`.github/workflows/ci.yml` runs all of this for each pull request, without a display, and makes the Windows cross-build. A
new package with tests is found by itself; a new version of Blood is set in `.github/actions/setup/action.yml`.

## Packages

| Package | Contents |
|---|---|
| `gn.contract` | `Snapshot`, `Command` and `service Backend`: all that the UI knows about the engine |
| `gn.engine` | The state (`Core`, without I/O), and the workers that do the I/O |
| `gn.mock`, `gn.demo` | The same service with fictional data, to look at the screens without an account |
| `gn.views`, `gn.uikit`, `gn.app` | Screens, controls, window |
| `gn.emulation` | The known consoles and emulators as data, and their rules: titles, discs, the choice of the emulator ([emulators.md](emulators.md)) |
| `gn.proton` | Rules for Windows games on Linux, without I/O: versions, projects that make them, the check of an archive, the line and the variables of a start ([proton.md](proton.md)) |
| `gn.cloud` | Rules for saves in the cloud, without I/O: records, portable paths, versions, matching, retention ([cloud-saves.md](cloud-saves.md)) |
| `gn.drive` | Google Drive: the sign-in, the calls, and a made-up Google for tests |
| `gn.romhash` | `gamenode-romhash`: reads game files and makes the hash of RetroAchievements, in its own process (rcheevos, libchdr, zstd, LZMA, bzip2 and miniz in `third_party`) |
| `gn.library` | Rules for the library: sorting, filters, merging |
| `gn.plugin` | What the app and a plugin share: `plugin.json`, permissions, messages |
| `gn.plugin_host` | Starts a plugin and talks to it |
| `gn.plugin_pack` | Packages: read, check, make and sign |
| `gn.plugin_sdk` | The plugin's side, to write one in Blood |
| `gn.plugin_tool` | `gnplugin`: makes keys, packages and update lists |
| `gn.steam`, `gn.epic`, `gn.gog`, `gn.xbox`, `gn.heroic`, `gn.lutris`, `gn.packages` | The plugins that come with the app, in `packages/plugin_*`. No other package uses them |
| `gn.local_achievements` | The extension that reads the achievements of DRM-free games from their files ([places and layouts](local-achievements.md)) |
| `example.shelf`, `example.diary` | Example plugins, in `examples/plugins` |
| `gn.account` | The GameNode API |
| `gn.store` | The database: the tables (`schema.blood`), the changes that write them, the reads, and the copies of the file |
| `gn.net` | HTTPS through the operating system: WinHTTP or libsoup 3. On Linux, reads to one server share connections, which close after 30 s without a request |
| `gn.os` | Saved sign-ins, tray, single instance, processes, files, pickers (small C parts) |
| `gn.login` | `gamenode-login`: the store sign-in window, WebView2 or WebKitGTK, in its own process |
| `gn.i18n`, `gn.text` | Texts (`texts.json`; run `scripts/gnb texts` after a change) and text rules |
| `gn.setup` | The setup program and the uninstaller for Windows |
| `gn.dev` | The tasks behind `scripts/gnb`: checks, builds, packages, texts and icons |
| `gamenode` | The program |
| `gn.windowlab`, `gn.fieldlab`, `gn.pluginlab`, `gn.uikit_gallery` | Programs for checks |

## Without a connection

The database is what the screens show, and a change is saved before it is sent. [offline.md](offline.md) has the
rules, and how to add a new kind of change.

## A picture of a screen

`gn.demo --shot FILE` writes a picture of a screen without a display, with the same `--library`, `--go` and `--pt` as the
window: `gn.demo --library emulated --go settings:emulators --shot page.png`. With this library, `--go game-import:playlists` opens
an import, `--no-progress` is an account without RetroAchievements, and `--go saves:emulated:tidal` shows saves that games share.

`--go pictures:<key>` opens the window "Game pictures" and `--go pictures:<key>:artwork` its second part. `--pictures
loading|failed|none|errors|states` shows its states, and `--library variants --go pictures:manual:drift` a game without a match.

## The pictures of a session, a month and a year

"Copy image" in the recap starts the program a second time with `--recap-image` and the texts. That process draws
the card in a window with no screen, puts it in the clipboard and ends, so the window of the user does not wait
and keeps no memory for it. The summary of a month or a year does the same with `--summary-image`, and its "Save
image…" gives the process the file that the user chose. `gn.contract.CardOrder` reads the arguments of both.
`gn.demo --card FILE` writes the card of a session to a file, and with `--card-summary` the one of a month.

The summary (`packages/engine/summary.blood`) is counted from the sessions of this computer when its page is open, and
nothing of it stays after. The storage worker tells when the days of the period begin, because daylight saving time
changes that, and reads the achievements of that time. The hour on the page and the days of Home still use the
present difference to UTC.

Insights (`packages/engine/insights.blood`) works in the same way: the storage worker reads the sessions once and counts
them (`packages/store/insights.blood`), and the core only names, chooses and rounds. An answer with an old number is
dropped, and the results leave the memory with the page. The storage worker gets the saved store
accounts, not only the confirmed ones, so that achievements count without a connection. `gn.demo --go insights[:achievements|:backlog]
--insights few|loading|failed` shows the states, and `--insights ready` its card on Home.

## Memory

Private working set (the "Memory" column of Task Manager), release build, Windows 11, AMD RX 9060 XT, window of
2308×927 at 150 %, a library of 1385 games. Measured on 2026-12-23; runs differ by about 2 MB.

| State | Memory |
|---|---|
| Started with `--background` (tray only) | 10.0 MB |
| Tray after the window was closed | 13–15 MB |
| Window open, "Installed" view | 45–47 MB |
| Window open, all games | 53–55 MB, 58 MB after scrolling through all of them |

The first start of a new build is 6–10 MB higher. The limits below were measured on the same computer:

| Program | Memory |
|---|---|
| Empty Win32 window | 1.8 MB |
| The same with a Direct3D 12 device and swap chain that draw nothing | 23–26 MB |
| The same after it released Direct3D | 5.3 MB |
| `gn.windowlab`, the smallest window with Blood's `ui` | 31 MB |
| GameNode that does not call `gn.views.draw` | 40–41 MB |

So 10 MB is possible only without a window. Blood's CPU mode (`BLOOD_UI_PREFER_WARP=1`) used 69 MB and
much more processor time.

Reading game files for their hash is the work of `gamenode-romhash`, which ends after it. On WSL2 with 1,000 made-up files of
1 MB, the private memory of the app was 209 MB before, 221 MB during the 3 s of the work, and 209–210 MB after it. A library of
5,000 emulated games needed 40 to 60 MB more than one without them, about 10 KB for each game.
The level itself says nothing about Windows, because the graphics driver of WSL2 needs most of it.

On Windows, release build of 2026-12-26 without plugins and without a connection, window of 1920×1200, with a library of only
emulated games:

| State | No games | 5,000 emulated games |
|---|---|---|
| Started with `--background` (tray only) | 5 MB | 28 MB |
| Window open, first page | 35 MB | 80 MB |
| Window open, list of the emulated games and details | not measured | 91 MB |

The memory while the files are read was not measured on Windows.

500 DRM-free games with 40 achievements each in their files, engine without a window on the Linux computer below, release build of 2026-12-30, private memory 30 to 50 s
after the start: 22.6–22.8 MB with the extension *Local achievements* and 19.7–19.8 MB without it, one run each. That is about 6 KB for each game with such files. A game without them keeps nothing.

Insights, on Linux (CachyOS, kernel 7.4, 16 threads, AMD GPU), release build of 2026-12-28 in a virtual screen of 1280×800, as a
guest without a network, with 500 made-up games over ten years, and 3,347 or 14,974 achievements. The jobs of the storage worker,
three times each:

| Part | 10,000 sessions | 100,000 sessions |
|---|---|---|
| Stories | 12 ms | 90–100 ms |
| Achievements | 12–13 ms | 97–107 ms |
| Backlog | 3–4 ms | 22–26 ms |

From the click to the first picture with the data, in a window of 1440×1000 with 1,388 games, 59,885 achievements and 10,000 sessions, three times
each. Before 2026-12-28 every part needed 210–280 ms, because the answer waited for the next quiet moment of the core and of the window:

| Part | Data on the screen |
|---|---|
| Stories | 15–23 ms, and 48 ms with all covers the first time |
| Achievements | 46–58 ms |
| Backlog | 8–20 ms |

The worker of the database gives its memory back when it has had no job for five seconds. A value from before that is too high, so read the
tray at least 20 seconds after the window was closed.

Private working set on Windows 11 in a virtual machine without a GPU (Direct3D draws in software, so the window needs more than in the
table above), release build of 2026-12-28, the same data, without a network. All parts were opened three times. Two runs with the page and
two without it for 10,000 sessions; two and one for 100,000:

| State | 10,000 sessions | 100,000 sessions |
|---|---|---|
| Started with `--background` (tray only) | 12–13 MB | 21–22 MB |
| Window before the page | 84–85 MB | 95–97 MB |
| Page | 93 MB | 142–144 MB |
| Tray, 6 s after the window, with the page | 12 MB | 70–103 MB |
| Tray, 20 to 35 s after the window, with the page | not measured | 22–23 MB |
| Tray, 6 s after the window, without the page | 12 MB | 21 MB |

On the Linux computer above, `/proc/PID/smaps_rollup` gave 53–57 MB in the tray 37 s after the window with 100,000 sessions, with and
without the page. Two runs at the same time share pages, so these values are only for a comparison with each other.

The window "Game pictures" on the same Linux computer, staged build of 2026-12-29 in a virtual screen, 1440×1000, a library of 1,363 games. Private memory from
`/proc/PID/smaps_rollup`; the start value differed by 9 MB between runs, so read only the differences in one run:

| State | Difference to before the window |
|---|---|
| Open, 18 artworks | +4 to +6 MB |
| Closed, after 5 s | +3 to +5 MB |
| Closed after ten openings, 12 s later | +6 MB, no growth after the first one |
| The same with one heap (`MALLOC_ARENA_MAX=1`) | 0 MB |
| While an own JPEG of 3840×2160 is read | about +63 MB for less than half a second |

So the window keeps nothing itself, and what stays are the heaps that glibc has for each thread. Before the loader freed the small pictures at the close
(`Loader.options_gone`), 23 MB stayed. Windows was not measured.

The window of MangoHud, staged build of 2026-12-29 in a headless gamescope session with three games, private memory from `/proc/PID/smaps_rollup`, one run:
87.2 MB before, 89.3 MB with the form and the preview open, 87.4 MB six seconds after the close, and 86.0 MB after ten more openings. So it keeps nothing. The game had no
artwork, so the picture of the preview is not in these values.

What keeps it low: workers, picture readers and the database exist only while there is work; the library view
is dropped while no window shows it (`Command.Watch`); achievement lists are read on demand; at most 96
pictures stay on the GPU when the screen does not need more (it can ask for 240), and only pictures that the screen wants now wait for a reader (`packages/app/loader.blood`);
a large JPEG capture is decoded at 1/8 or 1/4 (`load_capture`); the manifest selects the segment heap. Linux memory was not optimized or measured on
a real GPU.

## Rules

- The UI thread never waits: no file, network, database or image work in `draw` or `on`.
- The engine state changes only in `Core.handle`. Workers answer with a message.
- Starting and stopping games and listing the programs have workers of their own (`is_prompt` in
  `packages/engine/serve.blood`). A job that waits for the network must not be one of them.
- Never log tokens, cookies, credentials or request headers.
- Secrets of the user never use Blood's own TLS or crypto packages, which are not audited. The signatures of plugins and of
  updates use its Ed25519: the app has only the public side of it.
- Tests use temporary folders and local servers, never real accounts, and open nothing on the computer.

## Known defects

- Three dark pixels on placeholder covers on Windows at 150 % (`vendor/ui/PATCHES.md`).

## Not verified

Adding games to GameNode and sync with a real account, measured play time with the real server
([playtime-wire-contract.md](playtime-wire-contract.md)), sending a capture to the real server, starting and installing Steam games,
a real Heroic or Lutris, any part of the Xbox plugin with a real game, a real Secret
Service, restoring saves between two computers through the real Google Drive, saves in the cloud on Windows and on a Steam Deck,
a Google sign-in older than a week, tray clicks on a real Linux panel, the pointer on native Wayland, installing
MFG Unlocker on Windows, and frame generation with it on an NVIDIA card. Of the RTSS overlay: sensor values on a real graphics card, exclusive full screen
and a Vulkan game.
`docs/windows-verification.md` and `docs/linux-verification.md` list what was run on each system.
