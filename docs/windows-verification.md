# Windows verification

## First runs — 2026-12-23

Version 0.1.0 from uncommitted sources, cross-built on WSL2 with Blood 0.0.19 (`docs/development.md`).
The programs ran natively on Windows at 150 % scale, with a local test server, a temporary data folder and a
separate credential name. No real account or Steam library was used.

Verified:

- The release build starts signed in from Windows Credential Manager, syncs with the test server and
  uses about 130 MB.
- A watched folder check finds a DRM-free game. Matching it, adding it to favorites (sent to the server),
  starting it, the running state and the session timer work.
- Command palette with typed text, detail panel, settings, menus.
- Close to tray; a second start raises the window, and with `--background` does not.
- `gn.fieldlab`: 12 service checks good, none bad. The `gamenode-login` window opens.
- `install.ps1` and `uninstall.ps1` in a temporary folder: install, install again, refusal while the
  program runs, refusal of another program's folder, complete removal, Run key unchanged.
- Both programs have the icon, version and DPI manifest.

First run with a real account on the same day: browser sign-in to GameNode worked. The Steam window stayed
open after the sign-in, because it waited for data that the page did not give. The window now ends when
Steam sets its session cookie.

## Run with real accounts — 2026-12-23

The installed release build, signed in to GameNode and to Steam (1385 games, 5 installed), at 150 % scale.
A script sent window messages to the program, so this is not a check by hand with a mouse. Nothing was
added, installed, started or changed in the accounts.

Worked: Steam connection and its restore after a restart, family games, playtime, achievements with
pictures, search, filters, sort, groups, grid and list, selection of several games, context menu and "…"
menu, match window with server results, catalog search, command palette, every settings page, license
notices, game tools with the real OptiScaler versions, the native file picker (opened and cancelled), close
to tray, second start, minimize, maximize and restore. Memory stopped growing at about 360 MB in use after
scrolling through the library twice.

Defects found and corrected:

- The window always opened with its first size: it opened before the saved settings were read.
- The window place was saved only at a normal exit.
- Fast typing in a search lost letters.
- The wheel did not scroll with the pointer over a cover, and the right button did nothing.
- A click on an empty part of a panel closed the panel.
- Achievement pictures of every game were downloaded; now only those of the open list.
- The Steam account showed no name.
- The bar for several selected games cut its labels in a narrow window, and offered "Change status" for
  games that are not on GameNode.
- Secondary buttons had a border that the design does not have.
- License notices broke lines inside words.
- `install.ps1` failed when started in the usual way.
- An engine test opened a page of the GameNode server in the browser of the person who ran the tests.

Not verified: adding a game to GameNode, sync, starting and installing Steam games, the end of a play
session, start at login in the real registry, clicks on the tray menu, moving and resizing panels with a
real mouse, live folder-change notices, and installing OptiScaler.
This is not full acceptance on Windows.

## Memory work — 2026-12-23

The installed release build with the same real accounts, driven by window messages. `docs/development.md`
has the numbers and the limits. Worked after the changes: grid and list with all 1385 games, scrolling to the
end and back, detail panel, settings, achievements, license notices, close to tray and reopen with a second
start. Defect found and corrected: the app kept up to 260 pictures but the renderer has 256 places, so covers
could stay empty after a long scroll.

Start at login: the installed program now writes its Run value at each start. The
value was checked in the real registry; a login to Windows was not tried.

## After the removal of the old edition — 2026-12-23

The release build made from this branch was installed over the previous one. It opened the saved library
with the same accounts (1385 games, 5 installed), with its covers, icons and Portuguese texts, and used
9.8 MB in the tray. `gn.demo` showed the settings pages for tools, plugins and about, and the window for
license notices with its fictional text. The full notices were not opened in the installed program.

## Stores as plugins — 2026-12-23

`pluginlab` (`scripts/gnb plugin-test --windows`) ran in a temporary folder with the plugin programs of the
release build and a made-up account: 15 checks good, none bad. They cover installing a provider and an extension from signed
packages, the scan, the approval of an unknown program, start and stop of a game, the event and the form of
the extension, the refusal of changed files, and removal.

The release build was then installed over the previous one. With the real accounts, the Steam plugin
restored the saved sign-in and gave the same library (1385 games, 5 installed) with its play time; a running game was
seen. The pages for stores and plugins were opened. The sign-in window of the Epic Games Store loaded its page and
was closed without a sign-in. Memory: 10.3 MB started in the tray, 12.6 MB in the tray after the window was
closed, 47 MB with the settings open.

On the same day the user signed in to a real Epic Games account in the installed app, and the log
recorded a complete sign-in. Nobody checked an installed Epic game on this computer.

Not verified: an installed Epic game, the file window for importing a plugin in the installed app, a
plugin's own window, and an update from a real server. `gn.fieldlab` was not run again.

## Relational database — 2026-12-23

The release build was installed over the previous one and started without a database: the file of the earlier
build was moved away, because there is no import. The saved sign-ins of GameNode and Steam worked. The app
filled the tables again from the servers: 1421 library entries, and the achievements of 1385 games (59 878
rows) at about 60 games a minute. `PRAGMA integrity_check` and `foreign_key_check` found nothing. The file has
28 MB with all achievements. The app was ended by force and started again: it kept the rows and went on
with the download.

`pluginlab` ran again on Windows in a temporary folder: 15 checks good, none bad.

Memory with the saved data: 9.5 MB started in the tray, 47 MB with the window open, 11.6 MB in the tray after
the window was closed.
The first download of achievements used 32–35 MB in the tray, without a window, and memory went back to
11 MB when it ended.

## Architecture cleanup — 2026-12-23

Dev staged build (`scripts/gnb stage --windows`) and `pluginlab` (`scripts/gnb plugin-test --windows`),
cross-built on WSL2 and copied into a temporary folder on Windows 11 Pro 26H2 (build 26300), with a
temporary `GAMENODE_DATA_DIR` and no real GameNode account.

Verified:

- `pluginlab.exe`: 15 checks good, 0 bad (Epic, Steam with 5 installed games, manual, `com.example.shelf`,
  `com.example.diary`, launch approval, session count, extension form and settings, tampered-file refusal,
  and removal).
- `gamenode.exe --background`: starts in the tray, creates `gamenode.sqlite3` and its daily log cleanly.
- Second start of `gamenode.exe`: forwards activation to the first process and exits; the first process
  opens the `GameNode` window, and closing the main window hides back to the tray.

Not verified in this run: clipboard copy from a live UI click on Windows, real signed-in library interaction,
and `gn.fieldlab`.

## Session recap notification — 2026-12-23

Cross-built on WSL2. `scripts/gnb build gamenode --windows` compiled the whole program; that program was not
started. A small test program with the real `packages/os/shim/windows/desktop.c` ran natively.

Verified:

- A notification before the tray icon exists does nothing.
- Windows takes the notification with the large icon and reports that it shows it (`NIN_BALLOONSHOW`).
- The click message (`NIN_BALLOONUSERCLICK`, sent by the test) gives the event `recap`.

The installed release build, with real accounts, then showed the recap after a Steam game of 5 minutes, with the
time, the status and the rating. The achievements came 32 seconds after the end of the game, which looked like a
hang; the app now asks the store at once. The user installed that build and confirmed that the achievements answer at
once, that the captures of the session open, and that "Open folder" works. The notification had a small, unclear
icon; it now takes the 256×256 icon of the program.

Not verified in this run: Focus Assist, and a rating or status that is saved from the recap.

## Setup program, save search and picture of a session — 2026-12-23

Release build (`scripts/gnb stage --windows --release --archive`), cross-built on WSL2, on Windows 11 Pro 26H2
(build 26300).

Verified:

- `GameNode-Desktop-Setup-0.1.0.exe --quiet --dir` into a temporary folder: 5.6 s, files equal to the stage, the
  uninstall key and the start-menu link.
- The interactive uninstaller in that folder removed the files, the key and the link, and left the start entry of the
  real copy alone. The dialogs are in Portuguese.
- Three interactive updates over the real installation with the app open: the setup closed it, replaced the files and
  opened it again; the session was verified and 5 Steam games were found.
- The second update moved a real database to schema 4. A copy of it passed `integrity_check`.
- A search for saves with the bundled Ludusavi and the rule of a real Steam game found its folder (read only).
- `gamenode.exe --recap-image` wrote the picture to a file in 0.6 s, and to the clipboard in 0.3 s: the PNG was equal to
  the file, and the bitmap had the same colours at 6 points.

Not verified in this run: the SmartScreen warning for the unsigned setup program, the diary with real games, a restore
of the saves of a store game, "Copy image" from the window, and a capture sent to the real server.

## Pre-launch improvements — 2026-12-24

Release build (`scripts/gnb stage --windows --release --archive`, 26.7 MB setup program) and `gn.demo`
(`scripts/gnb build gn.demo --windows --dev`), cross-built on WSL2, on Windows 11 Pro 26H2 (build 26300) at
150 % scale.

Verified:

- `gn.demo --pt` rendered natively on Windows across 15 screens and dialogs (Home with update-ready banner,
  Free up space with a game and with zero installed games, library sorted by time to finish, game detail panel
  with rating section and unsaved-rating state without a duplicate error toast, diary with edit-session modal,
  month and year summaries, Settings > Backups, restore confirmation dialog, unreadable-data toast with stacked
  actions, Settings > About with update available, and problem report dialog) plus `--card` and `--card-summary`
  PNG exports.
- `scripts/gnb install --no-build` closed the running copy, replaced `C:\Users\cassi\AppData\Local\Programs\GameNode Desktop Blood`,
  verified `assets/version.txt`, and started `gamenode.exe` cleanly.
- The installed release created a pre-migration database backup copy (`gamenode-20261224-170805-update-14.sqlite3`,
  31.1 MB) before upgrading the schema, opened with the existing session verified, and ran all five Windows store
  plugins (`steam` found 5 installed games; `epic`, `manual`, `gog`, and `xbox` answered with 0 installed games).

Not verified in this run: a real GOG sign-in or installed GOG/Xbox game, interactive mouse/keyboard checks in
the installed window, a real self-update with a signed key, live playtime upload against the deployed server,
sleep/hibernate timing, and restoring a real database copy.

## Time limit of helper programs — 2026-12-25

`gn.fieldlab --limits` (`scripts/gnb build gn.fieldlab --windows`), cross-built on WSL2, ran natively on
Windows 11 Pro 26H2 (build 26300) in a new folder below `%TEMP%`, with a temporary `GAMENODE_DATA_DIR`:

- `cmd /c exit 1` with a limit of 30 s gave code 1, not "timed out".
- PowerShell that sleeps 20 s with a limit of 2 s was stopped and reported as timed out.
- PowerShell that sleeps 3 s and ends with code 4, without a limit, gave code 4.

Not verified: a store sign-in that stays open for more than five minutes, a sign-in that reaches its own
time, and a copy and a restore of saves that need more than five minutes (task 4.4 of
`fix-windows-helper-time-limit`).

## Rename of the uninstaller across drives — 2026-12-25

A throwaway build of `gn.fieldlab` with one call of `std.sys.Fs.rename` ran natively on Windows 11 Pro 26H2
(build 26300), in new folders below `%TEMP%` and on `F:`, which were removed after the run:

- A plain file from `C:` to `F:`: refused, the file stayed.
- A running program that renames itself from `C:` to `F:`: refused, the file stayed.
- A running program that renames itself on `C:`: moved.

So Blood's rename does not copy across drives, and the second place of the uninstaller (beside the app
folder, on its drive) works for a running program. The setup program and the uninstaller themselves were not
run (tasks 5.4 and 5.5 of `fix-windows-setup-folders`).

## Pre-launch fixes together — 2026-12-25

A local merge of the open pull requests #49 to #52, #54 to #56 and #58 to #67, cross-built on
WSL2, ran natively on Windows 11 Pro 26H2 (build 26300). It is not a commit of `main`.

- `gn.fieldlab`: 12 good, 0 bad, with a copy and a restore of saves and with OptiScaler. `--limits`: 3 good.
- `pluginlab`: 15 good, 0 bad. Steam found 5 installed games.
- Setup program, before #65 to #67 were in the build, with the app on `F:` and `%TEMP%` on `C:`, always with `--quiet`:
  a relative `--dir` gave exit 1 and changed nothing; `--dir F:\...\App\` installed; an uninstall with one app file held
  open gave exit 1 and kept the entry, the Start menu link and the uninstaller; the next uninstall gave exit 0 and
  left no folder, entry, link or file on `F:`.
- `scripts/gnb install --no-build` over an installation with real data, after the user closed the app: the app started
  with its signed-in session and found the 5 Steam games. The database passed `PRAGMA integrity_check` and kept its
  rows; the start with Windows, the links and the uninstall entry stayed.

Not verified: an update with the app open, an uninstall from "Installed apps" (tasks 5.4 and 5.5 of
`fix-windows-setup-folders`), a new sign-in, a real self-update with a signed key, a sign-in or a save copy of more
than five minutes, and Steam behind a folder link (#49).

## The .msi — 2026-12-25

A .msi of version 0.1.0 with a test folder ran natively on Windows 11 Pro 26H2 (build 26300) with `/qn`, without an administrator:

- The installation gave exit 0, the app and its uninstaller were in the folder, and "Installed apps" had one line.
- The same command again brought a deleted program file back. `/x` gave exit 0 and left no folder, entry or product.

The rows of the table for the removal ran in a .msi with another product, another folder and small programs in the place of the
real ones. An uninstaller that fails gives exit 1603, and the product stays. The next `/x` removes it, but the value `Msi` of
the package, which nothing reads, stays in the registry. When the app is already gone, `/x` gives exit 0 and removes the product.

Not verified: a start by double click, which also opens the app at the end, and an update from an older .msi.

## Offline changes — 2026-12-25

Development build of `feat/offline-first`, cross-built on WSL2, ran natively on Windows 11 Pro 26H2 (build 26300) in a new
folder below `%TEMP%`, which was removed after the run.

- `pluginlab`: 22 good, 0 bad. The new part adds a game and rates it without GameNode, starts the engine again, still
  without it, and lets GameNode come back.
- `gamenode.exe --background`, with its own data folder and credential, two waiting changes (a status and a rating), and
  a local server that opened 25 s after the script began: the app started with the saved account, called itself offline
  after 2 s, and kept both changes in the database. About 47 s after the script began it found the server by itself, and sent
  each change once. The tables were then empty, and the saved status was the new one. Private working set 14 s after
  the start, offline: 7.3 MB.

Not verified: the window and its new texts on Windows, a real account, a real loss of the network, and sleep.

## Emulators — 2026-12-25

Development build of `feat/emulator-retroachievements-support`, cross-built on WSL2, ran natively on Windows 11 Pro 26H2 (build
26300) in new folders below `%TEMP%`, which were removed after the run.

- `gn.fieldlab --arguments`: 2 good, 0 bad. The arguments of another process come back whole, with a space, quotation marks
  and other alphabets, and a process that ended gives none.
- The `ludusavi.exe` of the app, with `backup --preview` and made-up files, finds the save of a game in the folder for saves and
  in a folder of a core, also with `[!]`, `{a,b}` and `é` in the name. It leaves out save states and other games. For the
  layout of Dolphin it finds `Wii/title/*/*/data` and leaves out the contents.

### Real emulators — 2026-12-26

A throwaway program with the whole engine, a made-up GameNode server and its own data folder ran natively on the same computer
with free homebrew games, in folders with spaces and `é`: 29 good, 0 bad. The emulators were in
another folder that stood for `Program Files`.

| Emulator | Start from GameNode | Time | Saves |
|---|---|---|---|
| RetroArch 1.22.2, Gambatte 0.5.0 | yes | 11 s for a session of about 10 s | copied and restored, `saves\Gambatte\*.srm` |
| PPSSPP 2.0.2 | yes | 9 s for about 8 s | belong to the emulator; the game wrote none, so no copy |
| mGBA 0.11.0, described by the user | yes | 7 s for about 6 s | not checked |

- `gamenode-romhash` gave the hash of a real Game Boy file, and the table and the progress of the made-up server gave its
  achievements. RetroAchievements itself knows the MD5 of two of the games (13411 and 10582). No request had a hash or a path.
- A restore is refused while RetroArch is open, and brings the old file back after it closed.
- A game that another program started in RetroArch counts, once. A game without its full path in the arguments, as when the user
  chooses it in the menu, gets the time of the `.lrtl` file.
- `gamenode.exe` was stopped by force during a game and started again: it saw the running game, and the session ended with
  RetroArch. The stopped part has no time after its last save, which is at most one minute old.
- The window shows the library, the details and the page "Emulators" with 5,000 games. The memory is in
  [development.md](development.md).
- `scripts/gnb install --no-build` of the release build over version 0.2.0 with real data, with the app open: the app closed
  and started again with its signed-in session. The database went from 11 to 14 migrations, passed
  `PRAGMA integrity_check` and `foreign_key_check`, and kept the rows of every table.

Not verified: DuckStation, PCSX2, Dolphin, Ryujinx, Eden and Citron (start, time, saves), a save of a PSP game, a real setup of
RetroArch, ES-DE or EmuDeck, a real launcher as the other program, `gamenode-romhash` with other consoles, and a real account at
RetroAchievements (tasks 5.6, 8.7, 12.1, 12.2, 16.3, 16.5 and 16.6 of `add-emulated-games`).

## Shared connections to GameNode — not run on Windows yet

`perf/windows-api-connections` was only cross-built on WSL2, and its rule for which requests share a connection has a test on
Linux. Nobody ran it on Windows. To verify there, with a local test server that counts connections:

- The start with a large library opens a few connections and not one for each request, and the header `User-Agent` still has
  the version.
- Each change of the user (POST, PUT, DELETE) opens its own connection, and the server gets it once.
- After more than 30 s without a request, and after sleep or a change of the network, the next request works without a long wait.
- The memory in the tray is not higher than in the table in [development.md](development.md).

## Combined performance branch (`perf/10x-wins`) — 2026-12-26

Release build (`scripts/gnb stage --windows --release --archive`, 26.4 MB setup program, built with local version `0.5.2`)
cross-built on WSL2 and installed over the real 0.5.0 copy on Windows 11 Pro 26H2 (build 26300) via
`scripts/gnb install --no-build`.

Verified:

- Setup closed the running 0.5.0 copy, installed 0.5.2 into `C:\Users\cassi\AppData\Local\Programs\GameNode Desktop`,
  verified `assets/version.txt`, and started `gamenode.exe` cleanly.
- The app created a pre-migration database backup (`gamenode-20261226-215105-update-27.sqlite3`, 31.2 MB) and migrated
  the database to schema version 16 (adding `waiting_entry_changes.bulk`). A read-only copy passed `PRAGMA integrity_check`
  (`ok`) and `PRAGMA foreign_key_check` (no rows), keeping 1,431 library entries, 27 play sessions and 59,885 achievements.
- The main window (`GameNode`) opened and stayed alive (91.1 MB working set), the saved session verified cleanly, and all
  five Windows store plugins answered (`steam`: 5 games, `manual`: 1 game, `epic`/`gog`/`xbox`: 0 games) with no warnings
  or errors in `gamenode.2026-12-26.log`.

Not verified in this run: connection reuse counts against a local server, interactive mouse/keyboard scrolling and bulk
changes in the live window, sleep/hibernate reconnects, and `pluginlab` on Windows.

## The `ui` package of Blood 0.0.24, and a Windows without the VC runtime — 2026-12-27

The release setup (`scripts/gnb stage --windows --release --archive`) and `gn.demo` ran on a new Windows 11 Pro 25H2
(build 26200) in a virtual machine (WinBoat, QEMU/KVM), driven with an emulated mouse and keyboard. The machine has no
GPU, so Direct3D draws in software: this run says nothing about speed or about the drivers of real GPUs.

Found and corrected: neither this build nor the published 0.6.0 setup started there (`0xC0000135`, a DLL is missing).
Every program needed `VCRUNTIME140.dll`, which a new Windows does not have; games and other programs usually install it.
The link now takes the static VC runtime and keeps the Universal CRT of Windows, and `stage` stops when a program needs
that DLL.

Verified, with the corrected build:

- The quiet setup installs. The app, the sign-in program, the hash program and the four plugins start, and the first
  library check gets an answer from every store. The quiet uninstall removes the folder, the shortcuts and the registry key.
- The title bar moves the window; a double press maximizes and restores; a drag to the top edge maximizes and a drag down
  restores. The right and top borders and the bottom right corner resize; Win+Left snaps. The window has its shadow.
- Alt+F4 leaves the app in the tray (44 MB working set, 73 MB private), a second start shows the same window, `--background`
  shows no window, and the tray menu opens. The size, the place and the maximized state come back after a restart.
- The icon is right in the task bar, in the tray and in Alt+Tab.
- In a library of 328 games: one wheel notch moves 100 points with 3 lines in the Windows settings and 200 with 6; the
  right button opens the menu of the game; the scroll bar follows a drag that ends outside the window; the middle button
  does nothing; typed text filters the list.
- The scale changed from 100 to 125 and 150 % and back to 100 % with the window open. Text, icons and covers are sharp and
  in place, also after scrolling.

Not verified in this run: a real GPU, frame times, a move between two screens of different scale, round corners (this
machine draws none for any window), a real sign-in, and the `.msi`.

## Ludusavi 0.32.1: a stop and a full disk — 2026-12-27

`ludusavi.exe` 0.32.1 of the Windows package ran in the same virtual machine (Windows 11 build 26200), without the app, with
eight made-up files of 160 MB together and zip copies with zstd.

- **Stopped**: the program was ended at about 5, 20, 40, 60 and 80 % of a copy (a full one took 0.8 s). Each time the earlier copy was in the
  list and `validate` accepted it. Parts of the stopped copies stayed as `.ludusavi-tmp-*`, and the next copy that ended removed them. A sixth stop,
  planned at 95 %, came after the end of the copy.
- **Full disk**: on a disk of 260 MB, a copy that did not fit reported `failed` for its files. The earlier copy stayed and is valid, the space was
  free again, and the next small copy worked.

So the app writes copies directly into the history on Windows too. Not tried: a power cut, and a network folder.

## Insights and the update of the database to version 20 — 2026-12-28

The setup from the branch `feat/review-stats-storage` on Windows 11 Pro 25H2 (build 26200) in a virtual machine (WinBoat, QEMU/KVM) without a GPU, driven with an
emulated mouse and keyboard. The data was the same copy of a real data folder as in [linux-verification.md](linux-verification.md), and later
made-up data with 10,000 and 100,000 sessions. The firewall blocked every program of the app. The saved account was signed in with an invented
token in Credential Manager, so the app showed it as offline.

Verified:

- The published 0.8.0 was installed and opened the copy. The quiet setup of this build replaced it, and the first start updated the database from version 19 to
  20. Sessions, counters and sent totals were equal before and after, and the one game with sessions had its title.
- "Restore a copy…" with the copy from before the update started the app again. The same data was complete, and a copy from before the restore was there.
- Insights offline: the three parts with the real data for the account, and with the made-up data for a guest, where the fingerprint, eras,
  achievement pace, forecast and drop-off had results.
- Tab, Shift+Tab, Enter and Space choose the parts; Page Up and Page Down move the page.
- The memory with and without the page; see [development.md](development.md).

Found and corrected: the part with the focus had no sign of it. Every row of choices (`gn.uikit.segments`) now has a border in the brand
colour on the choice with the focus.

Not verified: a real GPU, the guest with the real data, the arrow keys in the fingerprint in a live window, a real sign-in, the update by the app itself, and the
`.msi`.

## MFG Unlocker — not run yet

Nothing of the change `support-several-game-tools` ran on native Windows: not the installation and removal of MFG Unlocker with a 64-bit program, not Windows Defender
while it is on, and not frame generation in a game with DLSS Frame Generation on an RTX 20, 30 or 40 card. `gn.fieldlab FOLDER PROGRAM ASSETS PACKAGE MFG_PACKAGE` does the first part.

## Blood 0.0.26 and its `ui` package — 2026-12-29

The release setup (`scripts/gnb stage --windows --release --archive`), `gn.demo` and `gn.fieldlab --limits` ran on Windows 11 Pro 25H2
(build 26200) in a virtual machine (WinBoat, QEMU/KVM) without a GPU (software Direct3D), driven with an emulated mouse and keyboard.
Server and update addresses were closed (`https://127.0.0.1:9`) and a temporary data folder was used.

Verified:

- `gn.fieldlab --limits` passed (3/3).
- Quiet install (`--quiet --dir`) installed all binaries, assets, plugins and the uninstall registry entry; quiet uninstall (`uninstall.exe --quiet`)
  removed the installed folder and registry entry.
- The installed `gamenode.exe` opened cleanly and all five Windows store plugins (`manual`, `xbox`, `epic`, `gog`, `steam`) answered with no
  startup errors.
- Alt+F4 left the app in the tray (40.4 MB working set, 41.9 MB private after 10 s); a second start brought back the existing instance;
  `--background` started hidden (29.4 MB working set, 53.7 MB private).
- `gn.demo --shot` (Home, large library, Insights) and `--card` rendered cleanly through Direct3D 12.
- Live `gn.demo --library large --go page:library` (328 games with mock cover JPEGs, using Blood 0.0.26's async D3D12 image upload ring):
  scrolling 30 wheel notches kept memory stable (135.6 -> 137.2 MB working set, 141.2 -> 145.3 MB private) with sharp covers;
  typing in the search filter narrowed the list, double-clicking selected a word with the I-beam cursor, right-clicking a card opened the
  game context menu and Esc dismissed it, and double-clicking the frameless title bar maximized the window.

Not verified: a real GPU, frame times, live DPI scale changes, multi-monitor scale moves, a real sign-in, and the `.msi`.

## Achievements of DRM-free games

Nothing of the change `add-drm-free-achievements` ran on native Windows. The files of a Windows program were made only in a Wine prefix on Linux
([local-achievements.md](local-achievements.md)). No real game was tested.

## RTSS with UAC on: the proof for `configure-rtss` — 2026-12-31

No GameNode code ran here, apart from the window of `gn.demo`. A small test program sent keys and read the shared memory. Machine: Windows 11 in a virtual
machine (WinBoat, QEMU/KVM) without a GPU, UAC on, RTSS 7.3.7, one user in the Administrators group. RTSS ran with High integrity and the other programs with Medium.

Verified:

- A program with normal rights wrote the layout and sent Ctrl+Shift+F12 with `SendInput` while RTSS ran with administrator rights. A game with normal rights in front showed the new layout.
- With a game that has administrator rights **in front**, the same key did nothing, and `SendInput` still reported success. The key from the keyboard loaded the layout.
  With a window of normal rights in front, the sent key loaded it, and the administrator game behind showed it.
- With Shift or Ctrl held on the keyboard the sent key loaded the layout. With Alt held it did not.
- `WM_CLOSE` to the main window of RTSS closed its windows but left the process running. `WM_QUIT` to the thread of the window `RivaTunerStatisticsServer` ended
  RTSS and its helper programs. At its end RTSS wrote `Profiles\Config`, and did not write `OverlayEditor.cfg` or `HotkeyHandler.cfg`.
- With `[Hooking]` `EnableHooking=0` in `Profiles\gamenode.exe.cfg`, RTSS drew nothing on a program named `gamenode.exe` and did not list it in the shared memory.
  Without that file it drew on the window. The hook library was in the process in both cases.
- The text of the layout is in `szOSDEx2` of the slot `RTSSOverlayEditor` after each load, also with no 3D program. An empty colour tag (`<C=1A2B3C><C>`) stays in that
  text and shows nothing. A layout without layers leaves no such text.
- `RTSSSharedMemoryV2` is gone after RTSS ends, also while a game that it drew on still runs.

Not verified: a real GPU and its sensors, exclusive full screen, Vulkan, OpenGL, a real game, anti-cheat, and another administrator account for the request.

## The RTSS overlay in the app — 2026-12-31

The branch of `configure-rtss`, cross-built on Linux. Machine: the same virtual machine as the proof above (Windows 11, WinBoat, no GPU, UAC on, RTSS 7.3.7,
one user in the Administrators group). No sign-in; the server, web and update addresses pointed at a closed port; own data folder. The games were two small
Direct3D test programs, added as DRM-free games. The first setup ran the staged build. The later steps ran `gamenode.exe` from `blood build` of the same
branch, which opens a console window and has no manifest.

Verified:

- *Settings* shows RTSS, and no Proton or MangoHud.
- With another action of RTSS on Ctrl+Shift+F12: "GameNode cannot add its shortcut to RTSS" and *Check again*.
- Setup: the confirmation, then the request of Windows for `gamenode.exe`, publisher unknown. *No*: "Windows did not give permission", nothing changed. *Yes*:
  the files had the values of [rtss.md](rtss.md), RTSS started again, and it no longer drew its FPS number on the window of GameNode.
- *Custom* and *Play*: the game showed the overlay.
- While the game ran: another preset, the horizontal layout, the 100% background, the lower left position and *Average and worst 1%* showed at once.
- Two games: both showed the profile of the game in front, also after the focus changed. A game that was *Off* showed the layout of the other game.
- *Off* with one game open removed the overlay. *Custom* again returned the former profile.
- *Average and worst 1%* had numbers, with no statistics line of RTSS, in a program without an RTSS profile of its own. The program that had one, with statistics
  on, showed the line of RTSS.
- F10 hid the overlay and showed it again.
- A game with administrator rights, started outside GameNode: no overlay while it was in front; it showed after the window of GameNode was in front. While it was
  in front and another layout was due, the open RTSS window said that a program with administrator rights is in front.
- Default limit 60: a refused request changed nothing; an allowed one was saved. A game with its own limit stayed at 30. A limit of 45 for that game applied
  while it ran, and *Use the default limit* then gave 60.
- *Remove from RTSS* while a game ran: "Close the game first". After the game closed: `Profiles\Config`, `OverlayEditor.cfg` and `HotkeyHandler.cfg` were the same,
  byte for byte, as before the setup; `Profiles\Global` and the profile of the test game differed only in the `Timestamp` line that RTSS writes;
  `Profiles\gamenode.exe.cfg` was gone.
- With RTSS running, the shortcut field of GameNode did not receive Ctrl+Shift+F12: Windows gave it to RTSS. So the message of GameNode about that key did not
  appear.

Found and fixed in this run:

- Right after the setup, the app said "RTSS is not running". The state was read before others could see RTSS. A second setup with the fix showed "RTSS is ready".
- The message about a refused request was at the top of the page, out of sight. It is now also a notification.
- "Same as default" was cut off in the menu of the FPS limit.

Memory, private working set in MB, two runs each after one start to warm up, each build with a new data folder. "Before" is commit `eaab2bba`, an
older `main`: it is 24 commits before the point where the branch started, so the difference also holds the work of those commits.

| State | Before | With the change |
|---|---|---|
| Started with `--background` (tray only) | 7.3 / 7.3 | 7.7 / 7.6 |
| Window open, first page | 84.2 / 81.4 | 84.9 / 81.5 |
| Tray 60 s after the window was closed | 10.8 / 9.5 | 12.0 / 10.0 |

With RTSS set up, one run: 9.3 MB in the tray, 8.3 MB while a game with a custom profile ran, 8.3 MB after it. No tray value is above the table of
[development.md](development.md). The open window is above it here, before and after the change alike; this machine has no GPU.

A second run on the same day used the staged build of the branch after its last fixes, with UAC off.

- Settings went from "RTSS is not set up" through the confirmation to "RTSS is ready".
- The note about keyboard and controller shortcuts showed in full in the window of a game.
- A program that already had a limit of 30 in RTSS showed that limit, and the game ran at 30 FPS with the overlay.
- "Close the game first" after *Remove from RTSS* went away when the game closed.
- Big Picture showed the RTSS page of Settings and the RTSS screen of a game, opened from Game Options, with a keyboard and a mouse.

Seen once, cause not found: RTSS was set up while the app ran, and Big Picture later took the full screen but kept the picture of the desktop window. The app
answered and its log had no error. A new start of the app cleared it. Seven more attempts, three of them with a new setup in the running app, did not show it.

Not verified: a real GPU and its sensors (in the first run the lines for temperature, clock and power of the graphics card had no number, and video memory said
4096.0GB), exclusive full screen, Vulkan, OpenGL, a real game, a game of a store, anti-cheat, *Play* of a game that asks for administrator rights,
*Start hidden*, a controller shortcut, Big Picture with a controller, a request answered with another administrator account, and a data folder whose path is
not in the code page of Windows.
