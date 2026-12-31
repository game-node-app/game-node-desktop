# Linux verification

## First run of the Blood edition — 2026-12-23

Version 0.1.0 from branch `fix/blood-steam-appinfo-v42-shards` (`a6ed6c15`), staged natively with Blood
0.0.19 (`scripts/gnb stage`, `packages/devtool/stage.blood` sets the version), at native scale on the
reference Linux desktop. The app used the real GameNode and Steam accounts and the normal data folder. It
read 19 installed games in 3 stores: 14 from Steam and 5 from the Linux package manager.

Verified:

- The program starts, signs in to GameNode and shows the saved library; the stores page and the
  catalog view open.
- The Steam scan reads the sharded appinfo cache (`appcache/appinfo/appinfo_XX.vdf`) and reports the
  runtime of every installed game: native Linux runtimes such as `scout 1.0` and `sniper 3.0`, Proton
  `11.0-100`, and the custom `Proton-LayeredOverlay`. Oxygen Not Included shows `native` + `sniper 3.0`,
  which is the fix of #37, not the result of the single `appcache/appinfo.vdf` file.
- The grid shows the Steam library with covers and its runtime badges.

Not verified: **no game was started from GameNode**, so the launch path, the session start and end, and
the playtime of a real game remain untested in this edition.

Defects found:

- **Importing a pre-existing plugin failed** with
  `plugins.problem.integrity` — *A file of the package does not match its list. The package may have been
  changed.* It is not known yet whether the package was built for the former edition and is simply
  incompatible, or whether the reader rejects a valid package. No plugin was installed in this run.
  *Later:* issue #41. Fixed in the code in #48: the app now says that such a package was made for an older
  GameNode. No new run on Linux confirmed it.
- **A false running session.** The status bar showed `Running: 0 A.D. · 0:02:04` while nothing was
  started. `0 A.D.` comes from the Linux package manager; the program matched one of its `/usr/bin`
  entries as an installed game, possibly the first of the list. The Rust and Tauri edition had the same
  defect and it was fixed there; this is a regression in the Blood edition.
  *Later:* issue #42. Fixed in the code in #48: the package plugin names the one program of each game, and
  only that program counts. No new run on Linux confirmed it.
- **Memory.** `btop` showed 383 MiB (1.20 % of 31.2 GiB) for `gamenode`, with 34 threads and about 0 %
  CPU after 5 min 35 s, with the window open on the installed view. That is far above the Windows
  numbers in `docs/development.md` (45–47 MB with the window open) and above what the reduced-RAM work
  describes. It is not profiled yet; the difference may also be how `btop` counts shared memory and GPU
  buffers. Open.

This is one early run, not full Linux acceptance.

## Sign-in address and keyring — 2026-12-25

On WSL2 (Ubuntu), without a desktop:

- `uninstall.sh` in a temporary `HOME`, with and without `XDG_DATA_HOME`: the entries of its copy
  (`gamenode-blood.desktop` and `gamenode-blood-<id>.desktop`, in the folder of `XDG_DATA_HOME` and in
  `~/.local/share/applications`) went; the entry of another copy and one of a launcher stayed. The former script left all of them.
- `gnome-keyring-daemon` 50.0, extracted from its package into a temporary folder, on a private bus (`dbus-run-session`) with a
  temporary `HOME` and `XDG_DATA_HOME`. With an unlocked default collection, the keyring tests of `gn.os` saved, read, changed
  and deleted a secret. Without a default collection and without a window for the prompt, saving failed with no file, and
  `dbus-monitor` showed `ReadAlias`, `CreateCollection` and `Prompt` for the save, and only `SearchItems` for the read.

Not verified: a prompt that the user answers or closes, KDE's Secret Service, the sign-in window with a frame of another host,
a real sign-in from the release `.tar.gz` on Arch with KDE and Firefox, a second copy, and `XDG_DATA_HOME` in a real session.
## Release archive in WSL — 2026-12-25

Version 0.1.0 from branch `fix/steam-stale-proton-record`, release build from `scripts/gnb stage --release --archive`.
It ran in **WSL2 on Windows (Ubuntu 26.04.1), with WSLg**, not on a native Linux desktop. Mesa had no access to
`/dev/dri`, so it drew with its software drivers (lavapipe for Vulkan, llvmpipe for GL). Nothing used a real account,
the normal data folder, the keyring or the network: `HOME` was a temporary folder, `GAMENODE_DATA_DIR` was a
temporary folder, the server and update addresses were `https://127.0.0.1:9`, and the D-Bus session was disabled.

Verified:

- `install.sh` from the unpacked `.tar.gz` installs into `~/.local/opt/gamenode-desktop-blood` and writes the menu
  entry. `uninstall.sh` removes both and keeps the data folder.
- The installed program starts as a guest and opens its window. The log names the system, and the scan of each
  store ends (Heroic found 1 game, the others 0).
- Session tracking with a made-up game: a sideload entry in a made-up Heroic folder. Its script runs `sleep`. A
  process started with `HEROIC_APP_NAME=fake1` for 100 s gave one row in `play_sessions` for `heroic:fake1`, with
  `started_at` at the start of the process and `ended_at` 99 s later.

Not verified:

- **Launch from the app.** Nothing clicked in the window. A launch of a Heroic game also needs Heroic itself.
- The recap, sync of play time to the server, and a real store.

Memory of this run, from `/proc/PID/smaps_rollup` with the window open on an empty library:

| | All backends of wgpu | Vulkan only (#62) |
|---|---|---|
| RSS | 209.5 MB | 181.1 MB |
| Anonymous | 68.1 MB | 50.0 MB |
| Threads | 85 | 51 |

With all backends, wgpu-native also started GL through EGL and loaded llvmpipe beside lavapipe. In the Vulkan-only
build, the largest parts were `libLLVM` of the software driver (58 MB, file-backed), the heap (28 MB), the files of the
app (26 MB) and `memfd:mesa-shared` (12 MB). The numbers are for software rendering in WSL. They tell nothing about a
real GPU, where the 383 MiB above was seen.

## AppImage in WSL — 2026-12-25

`GameNode-Desktop-x86_64.AppImage` of version 0.1.0, from `scripts/gnb stage --release --archive`, in **WSL2 (Ubuntu 26.04.1)
with WSLg**, with a temporary `HOME` and `GAMENODE_DATA_DIR`, no D-Bus session and no server. The file was in a folder with a space.

Verified:

- It starts from its FUSE folder, the scan of each store ends, and it stays open. `--appimage-extract-and-run` works too.
- A second start, and a start with a sign-in address, reach the first process and end with code 0.
- The file can be replaced while the app runs, and a start with `--restart` waits for the old process and opens.
- After `--appimage-extract-and-run`, the programs that the app starts get `APPIMAGE_EXTRACT_AND_RUN`, so a restart needs no
  FUSE either. A second start in this way forwards its address and leaves the files of the first one.
- The plugin processes do not get `APPIMAGE`, `APPDIR`, `ARGV0` or `OWD`.
- Two builds of the same commit with `SOURCE_DATE_EPOCH` are equal.

The update from a server is tested only by `gn.engine`, with a small file in the place of the AppImage. Not verified: another
distribution, a native desktop, a game, a real sign-in, and an update between two real releases.

## Offline changes in WSL — 2026-12-25

Development build of `feat/offline-first` in WSL2 (Ubuntu 26.04.1) with WSLg:

- `scripts/gnb plugin-test`: 22 good, 0 bad, with the same offline part as on Windows.
- `gamenode`, with a temporary `HOME` and data folder, a private D-Bus session with a made-up Secret Service, two waiting
  changes, and a local server that opened 25 s after the script began: the app started with the saved account and kept both
  changes. About 38 s after the script began it found the server by itself, and sent each change once.
- `gn.demo --offline`: the notice on Home in Portuguese, and the account page of the settings in English.

Not verified: a real keyring, a real account, a real loss of the network, and a native desktop.

## Linux parity, close-to-tray, and memory profile in WSL — 2026-12-26

Development build of `feat/linux-parity-and-store-grouping` (`scripts/gnb build gamenode --dev`) in **WSL2 on Windows
with WSLg**, using temporary `HOME`, `XDG_CONFIG_HOME`, and `GAMENODE_DATA_DIR`, `GAMENODE_API_URL=https://127.0.0.1:9`,
and `DBUS_SESSION_BUS_ADDRESS=""`. Not a native Linux desktop.

Memory from `/proc/PID/smaps_rollup` and `/proc/PID/status` (unstripped dev binary, empty library):

| | `--background` (tray / no window) | Window open (WSLg) |
|---|---|---|
| RSS | 55.5 MB (`55540 kB`) | 297.5 MB (`297480 kB`) |
| PSS | 48.5 MB (`48522 kB`) | 261.3 MB (`261342 kB`) |
| Anonymous | 14.5 MB (`14508 kB`) | 109.7 MB (`109660 kB`) |
| Threads | 16 | 56 |

Breakdown of the largest RSS mappings with the window open in WSLg:

- `libLLVM.so.21.1`: 60.7 MB (`60660 kB`)
- `[anon]` (driver allocations, thread stacks, surface buffers): 57.8 MB (`57828 kB`)
- `amdxc64.so` (WSL D3D12 driver via `libvulkan_dzn.so`): 47.1 MB (`47092 kB`)
- `[heap]`: 36.1 MB (`36088 kB`)
- `dist/dev/gamenode` (dev binary): 30.8 MB (`30828 kB`)
- `/memfd:mesa-shared`: 12.0 MB (`12000 kB`)
- `libvulkan_lvp.so`: 9.1 MB (`9112 kB`)
- `libwgpu_native.so`: 6.7 MB (`6740 kB`)

In WSLg, the Vulkan loader loads both `libvulkan_dzn.so` (with `amdxc64.so` and `libd3d12core.so`) and Mesa's
`libvulkan_lvp.so` (with `libLLVM.so.21.1`). With `--background`, no Vulkan instance or window is created and RSS stays
at 55.5 MB (14.5 MB anonymous). On close-to-tray, `vendor/ui/linux/wgpu_linux.c` releases the wgpu surface, device,
instance, and atlas caches and calls `malloc_trim(0)` (`vendor/ui/PATCHES.md`).

Not verified: native Linux GPU RSS (where the earlier 383 MiB figure was measured), tray icon menu click and
close-to-tray reopen in a native desktop session, Ludusavi live backup execution on Linux, Epic Linux AppImage launch,
and Steam `config.vdf` edits against a live Steam installation.

## Exact scale on Wayland — 2026-12-27

Release build with a frame timer, on CachyOS (KDE, Mesa 26.3.3, Radeon RX 9060 XT), in a virtual KWin (`kwin_wayland --virtual`)
of 3440x1440 at 60 Hz and 150 %. The library was a copy with 1353 games and their covers, as a guest.

| | Whole scale (before) | Exact scale |
|---|---|---|
| Scale of the window, 2293x960 points | 2.00 | 1.50 |
| Video memory, library open | 315 MB | 271 MB |

- The scale changed to 125, 200, 100 and 150 % while the app ran; the window followed each time.
- A window of 5160x2160 points asked for more covers than the 256 places of the renderer. While the list scrolled, all uploads
  failed from then on. `Loader.want` now takes 240 at most, and the uploads continued in the same run. A test in
  `loader_tests.blood` has this case.

Not verified: the sharpness by eye, a real screen at 160 Hz, two screens with different scales, and a compositor without the
two protocols.

### Again with Blood 0.0.24

The staged build (`scripts/gnb stage`) with the `ui` package of Blood 0.0.24, in a virtual KWin with an empty data folder:

- The app started at 150 % and followed 125, 200 and 150 % while it ran. The log of the Wayland messages has no protocol error.
- Ten `gn.demo --shot` runs, compared with the former `ui` package: at most 383 pixels of a picture differ, on the edges of
  letters and icons.

Not verified: the X11 window, and the mouse, the wheel and the keyboard in a live window.

## Windows games through Proton — 2026-12-27

Branch `feat/proton-games`, release build from `scripts/gnb stage --release`, on CachyOS with an AMD GPU. The app ran in a **headless
gamescope** session (1280×800), with the mouse and the keyboard of `xdotool`. `HOME` was a temporary folder with a made-up Steam folder that had
GE-Proton10-34 and GE-Proton11-20; the GameNode server address was closed; no real account, Steam or data folder was used. The game was a small
Windows program that opens a window, writes a save and ends.

Verified:

- Adding a `.exe` with the file picker, its badge, Game settings and its Proton options.
- The Proton page with the real answer of GitHub. Installing Proton-CachyOS (333 MB, about 11 s; the memory of the app went from 184 to 192 MB).
  A cancelled GE-Proton left nothing in the folder. Removing a version, with the confirmation.
- First start with a new prefix, with the preparing state. Play directly after Cancel gave one game and one session. Cancel ended every process in about 1.5 s and recorded no session.
- Play time: the session began with the process of the game, not with Proton, and ended with it. GameNode ended during play because its window was destroyed: the
  game went on, and GameNode counted it again after a restart. The time between was lost, as for other games.
- A `.bat` file in a folder with a space, and `winecfg`, in the prefix of the game.
- Backup and restore of a save in the prefix, by hand, and the automatic backup after a session, which copied a new file.
- Without a network (a network namespace of its own): a start with the runtime of umu present worked; without the runtime the app said that the first start
  needs a connection.
- A missing version, and a program that ends at once: each has its notice, the second one with the log.

Defects found and fixed in this run: Python was reported as missing when `python3` is a link; the loader of Wine counted as play some seconds too early; a
chosen save folder did not copy the files directly in it; the missing network was reported as a general failure.

After the checks of save paths came from `main`, the save code of the engine ran again with the real Ludusavi 0.31.0, without the app and its window:
copy and restore of a save in the prefix, with the data folder behind a link. Before the fix, such a copy was refused.

Not verified:

- The AppImage (`mksquashfs` was not on the computer), and a real desktop session.
- A real Steam: that it lists an installed version after a restart, and a Steam game with it.
- A real game, a real installer, a `.msi` file, components of winetricks from the app, GameMode and MangoHud.
- A clean quit of GameNode during play, saves only in the registry, and Flatpak Steam.

## Saves in the cloud — 2026-12-28

Branch `feat/cloud-save-sync`, on CachyOS with an AMD GPU.

**With a made-up Google Drive.** The AppImage of `scripts/gnb stage --release --archive` ran in a headless gamescope session (1280×800), with a temporary
`HOME`, made-up games and `gn.fakedrive` on this computer. Verified in this and earlier builds of the branch:

- Connect, the first copies, the state in the settings, the page of the game and the save window.
- A conflict with its two sides, *Use these*, a restore, and the copy that the app makes before it.
- A deletion that fails shows its message, and the copies stay when the user goes back to *Sync*.

**With a real Google account.** The AppImage ran in the KDE session, with the usual data folder:

- The upgrade of the database from version 18 to 19 kept the library and the sign-in.
- Sign-in in the browser, and the upload of a copy of Path of Exile 2 (Steam, Proton) made after a session. The local copy is equal, byte by
  byte, to the file of the game.

Not verified: a restore from the real Google Drive, two computers, Windows, a Steam Deck, a full real Drive, and a sign-in older than
seven days. The memory in the tray on Linux was about 1.5 MB more than before; on Windows it was not measured.

## Game tools with Proton — 2026-12-28

Branch `feat/linux-optiscaler-support`, on CachyOS with an AMD GPU, with Proton Experimental 11.0-100 in its Steam Linux Runtime container and temporary prefixes. The "game" was a
small Windows program that loads the seven libraries whose names OptiScaler can take. No real game was used.

Verified:

- With test libraries: only `dxgi` and `d3d12` came from the game folder without `WINEDLLOVERRIDES`; with it, all seven did. `DXGI.DLL` was taken for `dxgi.dll`.
- With the real OptiScaler 0.9.5, whose SHA-256 was equal to the published one: it started and wrote its log as `dxgi.dll` without the variable and as `winmm.dll` with it. As
  `winmm.dll` without the variable it did not start.
- `gn.fieldlab` with the same package: the engine installed it and gave the folder back as it was. Its checks of saves and of a start failed, because `ludusavi.exe` was not given.
- The path of the program was in `/proc/<pid>/maps` while it ran.

Not verified:

- The menu of OptiScaler and its upscaling in a real game, a Steam game with the launch options, and an installation from the window of the app.
- Other versions of Proton, Heroic, Lutris and the Epic launcher.

## Insights and the update of the database to version 20 — 2026-12-28

The branch `feat/review-stats-storage`, release build, on CachyOS with an AMD GPU, in a virtual KWin with Xwayland and a simulated mouse. The data was a copy of
a real data folder: 1,388 games, 100 counters of a store, 3 sessions and 59,885 achievements. The app had no network and no access to the real
data folder; the Steam folder was there to read only. The account was signed in through a made-up Secret Service with an invented token, so the
app showed the saved account as offline. For the guest, the rows of the account were given to the guest in the copy.

Verified:

- The published 0.8.0 opened the copy, and then this build updated it from version 19 to 20, for the account and for the guest. Sessions, counters and sent
  totals were equal before and after. Each counter had its first reading, and the one game with sessions had its title.
- The app made a copy before the update. "Restore a copy…" with that copy started the app again: the same data was complete, and a copy
  from before the restore was there.
- Insights opened offline with its three parts, for the account and the guest. Drop-off point had results from the store counters. The other cards had
  too little play and said what is missing; the 0 achievements during a session were equal to a count in the database.

Not verified: the page with real data that is enough for every card, the keyboard in a live window (simulated keys did not reach the app), a real
sign-in, the update by the app itself, and going back to 0.8.0 after the update.

## The new look of Insights — 2026-12-28

The branch `feat/redesign-insights-screen`, the staged build (`scripts/gnb stage`), on CachyOS with an AMD GPU, in a virtual KWin with Xwayland, 1440×1000
and a simulated mouse. The app had no network and no access to the real home folder. The data was a copy of a real library of 1,388 games with its covers and
achievements, given to the guest. Its sessions, the sizes of 12 installed games and the play times of zero were made up, so that every card has data.

Verified:

- Insights opens from the menu of the app, and its three parts show their cards with the real covers. The page moves with the wheel.
- "On and off" above the relationships leaves only these games, and the info button shows what the card counts.
- The month and the settings open with their shorter texts.

Verified only in `gn.demo`, with fictional data: too little data, Portuguese, and a window of 760 px.

Not verified: the keyboard in a live window, and Windows.

### The ways to Insights, and database version 21 — 2026-12-28

The same branch, box and kind of data, with a new staged build and a database of version 20.

Verified:

- The app moved the database from version 20 to 21. It made a copy first, the 1,388 games and 460 sessions stayed, and the integrity check of SQLite was good.
- Home showed the card of Insights. The item in the sidebar opened the page, `insights_seen` was saved, and the card was gone from Home.
- The sidebar has no item for the catalog, and no empty "Browse" part.

Verified only in tests or in `gn.demo`: the buttons of the card, the link in the week card, and Portuguese.

Not verified: a restart after the card was seen, the keyboard in a live window, and Windows.

## The .deb and the .rpm — 2026-12-28

Packages from `scripts/gnb stage --no-build --release --archive`, with the published Linux programs of 0.9.0 and the versions
`0.10.0-nightly.20261229000000` and `0.10.0`. Containers of Ubuntu 24.04, Ubuntu 26.04, Debian 13 and Fedora 45, with Xvfb and no network while
the app ran.

Verified in each container:

- The nightly package installs with its dependencies, and the stable package of the same version upgrades it.
- No program of the app misses a library, and the files belong to root.
- `/usr/bin/gamenode` opens the window and all plugins answer. GameNode Desktop is not in its own library (seen on Fedora).
- The removal deletes `/opt/gamenode` and the command, and keeps the data of the user.

Not verified: a real desktop session with its menu, tray and keyring, the sign-in to a store, Wayland, and the workflows, which run only on `main`.

### The update of a package from the app — 2026-12-28

A new build with a key only for this test, as 0.10.0 and 0.11.0, and a server in the container. A rule of polkit gave the permission in the place of
the password, because a container has no desktop that asks.

Verified:

- Debian 13 and Fedora 45, in the window: Settings > About found 0.11.0, *Update* installed it with `apt-get` and `dnf`, and *Restart now* opened
  0.11.0.
- Fedora 45, without permission: nothing was installed, the message said why, and *Install now* worked later without a new download.
- Ubuntu 24.04, the process of root alone: it refused a changed package, a file without an end, a changed description, the other channel and the
  same version again. A good package was installed, and no folder stayed in `/var/cache`.

Not verified: the question for the password in a real desktop.

## Several game tools, with MFG Unlocker — 2026-12-29

Branch `feat/multiple-game-tools`, on CachyOS with an AMD GPU (Radeon, Navi 44), with Proton Experimental 11.0-20261221 and Proton-CachyOS 11.0-20261204, in the Steam Linux
Runtime container and temporary prefixes. The "games" were small 64-bit Windows programs. No real game was used.

Verified, with both versions of Proton:

- With test libraries: `dxgi`, `d3d12`, `d3d11` and `dinput8` came from the game folder without `WINEDLLOVERRIDES`; `winmm`, `version`, `dbghelp`, `wininet`, `winhttp`,
  `xinput9_1_0` and `dsound` only with it.
- `PROTON_NVIDIA_NVCUDA=1` on this AMD card: a program made a Direct3D 11 and a Direct3D 12 device with and without it.
- The real MFG Unlocker 1.8.2 as `version.dll`: it loaded from the game folder, passed the calls on to the library of Windows, made its folder `MFG-Unlocker` with a log, and the
  program still made both devices.

Verified in the app (`scripts/gnb stage`, a headless gamescope of 1280×800, simulated mouse, temporary `HOME` and data folder, a closed address for the GameNode server):

- A made-up Steam game with a `version.dll` of its own: MFG Unlocker 1.8.2 came from GitHub, and its library was equal to the one of the package. OptiScaler 0.9.5 went
  beside it as `dxgi.dll`. After both were removed, the folder had only its two first files, and `version.dll` had its first content.
- A DRM-free game (its registration was written into the database, not made with the file picker): MFG Unlocker was installed, and Play started the game with Proton-CachyOS through umu.
  The process had `version=n,b` in `WINEDLLOVERRIDES` and `PROTON_NVIDIA_NVCUDA=1`, and the library loaded. After the removal its folder `MFG-Unlocker` stayed.

`gn.fieldlab` with both real packages: a name in use was refused, both tools were installed, and each removal took only its own files. Its checks of saves and of a start failed, because
`ludusavi.exe` was not given and the program was one of Windows.

Not verified:

- **Frame generation.** This computer has no NVIDIA card, so nothing here shows that MFG Unlocker makes frames on an RTX 20, 30 or 40.
- A real game, the launch options in a real Steam client, OptiScaler and MFG Unlocker running together, and other versions of Proton.

## Game pictures — 2026-12-29

The branch `feat/desktop-cover-artwork-selection`, the staged build (`scripts/gnb stage`), on CachyOS with an AMD GPU, in a virtual KWin with Xwayland, 1440×1000
and a simulated mouse. The app had a private home folder and, where it says so, no network. The data was a copy of a real library of version 21 with 1,361 matched
Steam entries and their covers, given to the guest, and two made-up DRM-free games. GameNode and IGDB were the real servers.

Verified:

- The app moved the database from version 21 to 22. The own cover of a DRM-free game from the former version still showed, and the integrity check of SQLite was good.
- Covers and 17 more artworks of Hades showed, those with transparency last. The window closed, and `options/` was empty.
- A chosen cover showed in the grid, the detail pane and the match row. Two Steam entries and a DRM-free game with the same match showed the same cover.
- A chosen artwork showed in the detail pane.
- A PNG as the cover and a JPEG of 3840×2160 as the artwork. The original PNG was then moved away, and the cover showed after a restart. The file of the former
  artwork was deleted at the close. A cancelled dialog changed nothing, and a text file with the name `bad.png` gave the message and changed nothing.
- Restart without a network: the chosen pictures showed. The window opened, said that the options could not be loaded, and showed the current choice.
- A deleted file of a chosen cover: the choice stayed without a network, and the file was downloaded again with one.

The file dialog was a small portal made for this test, which answered with the name of a file.

Twice the picture of the window was more than one second old: once at the first opening without a network, and once after a click on "Artwork". Steam, which a click had
started in the box, had a window over the app in the first of these runs. It did not happen again in five more runs, also not in pictures that KWin took. The reason is
not known.

Not verified: a signed-in account, two different stores with one game, a real file dialog, the keyboard in a live window, Portuguese in the live window (only in
`gn.demo`), Wayland, and Windows.

## Keyring that starts late — 2026-12-29

The C code of `gn.os` in a small test program that asks every 2 seconds, on private buses with temporary folders. Not the app itself.

- `ksecretd` 6.33.0, which another program started after 3 seconds, by two of its names: no service at first, then the service was found.
- A made-up locked keyring that came after 3 seconds and got its password 3 seconds after the question: the secret was read.
- With the time limit shortened to 5 seconds and an answer after 8: the secret was read, and a deletion gave up after 5.
- A closed window and a keyring that ended end the wait. A service that has the name and never answers is an error, not a missing
  service, also when a secret is saved.
- With a made-up keyring that never gets its password and the limit shortened to 3 seconds: a read still waited after 5 seconds,
  ended at once when the program said that it ends, and a new read then ended after 3.
- The keyring test of `gn.os` with a made-up keyring that is open: a saved secret went to it, and the old copy in the private file was gone.

Not verified: the automatic login of a real desktop session with an installed build, and other real keyrings.

## Blood 0.0.26 and its `ui` package — 2026-12-29

The staged release (`scripts/gnb stage --release`) and `gn.demo` on CachyOS with an AMD GPU:

- `scripts/gnb check-all` (39 packages), `scripts/gnb test-all` (34 packages, 1,280 tests), `scripts/gnb plugin-test` (22 checks),
  and `scripts/gnb texts|icons|emulators --check` passed.
- `gn.demo --shot` (Home, Library, Insights, Settings), `--card`, `--card-summary` and silent `--headless-render`
  (without the removed `UI_HEADLESS_STILL` patch) rendered cleanly.
- The staged `gamenode` ran in a virtual KWin (`kwin_wayland`) with temporary home and data folders and closed server addresses:
  all six Linux store plugins (`manual`, `heroic`, `epic`, `steam`, `lutris`, `packagekit`) answered, and live fractional scale
  changes (`100 -> 125 -> 200 -> 150 %`) completed with no Wayland protocol errors.

Found and corrected: `scripts/blood-clang` added linker flags on Blood 0.0.26's `-v` compiler probe, which disabled compiler caches.
`blood-clang` now forwards probe calls directly to Clang.

Not verified: an X11 window, interactive pointer and keyboard input in a live Linux window, and an installed AppImage/deb/rpm.

## MangoHud — 2026-12-29

Branch `feat/configure-mangohud`, on CachyOS with an AMD GPU and MangoHud 0.8.4. The staged release ran in a headless gamescope session with temporary home, data and
runtime folders and closed server addresses. The "game" was a copy of `vkcube`, written into the database of that folder as a native DRM-free game.

Verified:

- *MangoHud…* in the menu of the game opens its window. With *Custom*, the program started with `MANGOHUD_CONFIGFILE` and the libraries of MangoHud, and the overlay showed the chosen values.
- A change from *Basic* to *FPS only* during the game reached the same process.
- *Off* during the game hid the overlay. With *Off* before the start, the program had no variable of MangoHud.
- In the container of the Steam Runtime, without a game, the file of GameNode and MangoHud could be read.
- The memory of the window: [development.md](development.md).

Found and corrected: *Off* during a DRM-free game deleted its file, and MangoHud then showed its own overlay.

Not verified:

- Any real game, and a DRM-free Windows game with Proton.
- Steam, Heroic and Lutris with their real files: activation, a change during the game, *Off*, removal, and the file before and after. The tests of the plugins use made-up files.
- An emulator, the FPS limit and the toggle key in a game, and a game that rejects overlays.

## Achievements of DRM-free games — 2026-12-30

Change `add-drm-free-achievements`, on CachyOS. The whole engine without a window, the real extension `gn.local_achievements` and Ludusavi 0.32.1 ran in temporary folders
without a network. The "game" was our own program from [local-achievements.md](local-achievements.md), which unlocks two made-up achievements and ends.

Verified:

- The program was added as a DRM-free game, with a save folder chosen by hand, and started from the engine. Before its first unlock there was no achievement section.
- After it ended, the details had 2 of 4 achievements with their names, and the diary had both. After a session of more than five minutes, the recap had both too.
- The copy of the saves had the save, `GSE Saves/990001/achievements.json`, and a file that we put in `GSE Saves/990001/remote`.
- `gn.demo` drew the details, the window and Big Picture with and without a total, in English and Portuguese.

Later, in the window of the app: Baba Is You, a Windows program with Proton, with a compatibility layer and one unlock that was forced. The app read it from `GSE Saves/736260` in the
prefix, with its date, and showed 1 of 18 with the names of the list beside the program. That list had no icons, so the app now takes the list of the store first. The icons after this correction were not seen in the window.

Not verified: every other place of [local-achievements.md](local-achievements.md) (only samples written by hand), an unlock during normal play of a real game, and Google Drive.
