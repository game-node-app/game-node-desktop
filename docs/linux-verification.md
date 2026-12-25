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
