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

## Epic Games on Linux — 2026-12-25

Development branch `feat/linux-epic-appimage`, on the reference Arch Linux machine with the native
Epic Games Launcher AppImage `0.139.0+g4a988bb` and the installed games of the spike. The Linux plugin
was staged with `scripts/gnb stage` into `dist/linux/GameNode/plugins/gamenode-plugin-epic` beside the
host, with its `plugin.json`.

Verified:

- The staged Epic plugin scans the real `~/.local/share/com.epicgames.eglv2` root and returns four
  games with their install folders, namespace and catalogue item: Torchlight II, Prison Architect,
  Into the Breach and Darkest Dungeon. The installed add-on of Darkest Dungeon is left out; the names
  come from the launcher's library cache.
- `scripts/gnb test gn.epic`: the Linux adapter fixtures cover the header, a replaced record, a
  half-written last line, add-ons with and without an account, engine builds, missing launcher, changed
  layout, oversized metadata, kept names and the library-cache/folder fallbacks.
- `scripts/gnb test gn.os`: the Epic Proton rule finds a 32-letter id from `STEAM_COMPAT_DATA_PATH`
  below `/com.epicgames.eglv2/compat/runtime/`, and an unrelated process gets no Epic session. AppImage
  detection ignores the temporary mount and other AppImages. Registering an AppImage handler writes
  the quoted `Exec`, checks `xdg-mime`, refuses a vanished AppImage, and the wait limit hands over after
  five seconds while the program keeps running.
- `scripts/gnb test gn.engine`: missing handler and handler pointing elsewhere produce the offer with
  the detected path; confirming writes the desktop entry, registers it and retries the launch; cancel
  changes nothing; a vanished AppImage is reported; without an AppImage the missing handler is
  `NoHandler`, and without `xdg-mime` the address opens as before.
- `scripts/gnb test gn.views`: the warning shows the path and asks before configuring, offers to open
  with an existing handler, shows a failed step and disables the button while busy.
- `scripts/gnb plugin-test`: the official Epic plugin loads on Linux and answers in the plugin check.
- `openspec validate add-linux-epic-store-plugin --strict` passes.

Not verified in this run:

- Sign-in with a real Epic account in the packaged app, the owned catalogue and the `epicgames`
  play-time totals, and installing/playing through the launcher with the handler warning and repair in
  the packaged UI. The real `xdg-mime` handler of the reference machine was not changed by the test
  run; the tests use a temporary applications folder and a fake `xdg-mime`.
- A real running game with the new process rule, its elapsed timer, the session end and the Epic
  counter total. The rule was tested with real `/proc` processes and the spike's recorded values, not
  with the game running.
