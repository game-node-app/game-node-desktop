# Proposal

## Why

GameNode Desktop does not know emulators. A person who plays console games on this computer has to add each emulator as a
DRM-free game, and then all its games are one entry with one play time. On Linux not even that is possible. The website
already connects RetroAchievements, but the app shows nothing of it.

A plugin for each emulator would mean dozens of programs, dozens of "stores" in the library and the same code many
times. Emulators differ in little: where the program is, what it opens and which arguments it takes. That is data.

## What Changes

The change covers two repositories: this one and the GameNode server (`game-node-server`). Applying it means to change both,
and to open a pull request in each. The app has three phases, and each one can be released by itself.

**The server, first**

- The server counts the play time of the app and of RetroAchievements once for the same game and console.
- It gives the table of hashes of a console, and the progress of the user in one RetroAchievements game.
- This is one pull request in `game-node-server`, made with the tasks of this change. It is deployed before phase 1 of the
  app is released, so the app has no special behaviour for a server without it.

**Phase 1, emulated games**

- One provider of the app, "Emulated", holds the console games of this computer, on Windows and Linux.
- Each emulator is a definition in a data file. The first ones are RetroArch, DuckStation, PCSX2, PPSSPP, Dolphin,
  Ryujinx, Eden and Citron. The app finds the installed ones; the user can choose a program or add another emulator.
- The user chooses game folders and the console of each. A folder with one subfolder for each console is recognised.
- Play starts the game with the emulator of its console. The choice can be changed for a console and for one game.
- Sessions, diary and recap work as for every other game that GameNode starts.
- The play time goes to GameNode with the console of the game.
- Games are matched by title and console. Add to GameNode uses that console, not PC.
- Settings gets a page "Emulators".

**Phase 2, RetroAchievements**

- The app recognises a game by its contents, with a table of hashes that comes from GameNode. No hash leaves the computer.
- This works for every file format that the app lists for a console, also the compressed ones such as `.rvz`, `.chd`, `.cso`,
  `.pbp` and `.7z`. Which emulator the user has makes no difference.
- The RetroAchievements id gives a sure match, and arcade games get their real titles.
- Achievements and progress come from the connection on GameNode and show in the details, the list and the recap.

**Phase 3, other programs and saves**

- Games that were opened outside GameNode count, on Windows and Linux, also the ones chosen inside RetroArch.
- Import of the playlists of RetroArch and of the game folders of ES-DE and EmuDeck.
- Save backups for emulated games on Windows.

## Out of scope

- Unlocking achievements, or signing in to RetroAchievements in the app or in an emulator: the emulator does this.
- The difference between casual and hardcore unlocks, leaderboards and subsets: the server does not have them either.
- Play time of a game chosen inside an emulator other than RetroArch.
- The formats `.tgc`, `.nfs`, `.dol` and `.elf` of Dolphin: a file of these does not become a game in the library.
- Copies of save states, and save backups on Linux, where the app has none.
- Game tools for emulated games, and emulator definitions from plugins.
- Downloading, installing or updating emulators, cores, system files or games.

## Capabilities

### New Capabilities

- `desktop-emulated-games`: emulators, game folders, emulated games, how they start, and import from other programs.
- `desktop-retroachievements`: which RetroAchievements game a file is, and the progress of the user in it.

### Modified Capabilities

- `desktop-providers`: the app has a second provider of its own.
- `desktop-library`: Play starts an emulated game, and the console is visible.
- `desktop-playtime`: which process belongs to an emulated game.
- `desktop-measured-playtime`: the time of emulated games goes with its console and counts once.
- `desktop-account-library`: a new entry gets the console of an emulated game.
- `desktop-game-matching`: match by RetroAchievements id, or by title and console, and what is sent for it.
- `desktop-achievements`: a source of achievements that is not a store.
- `desktop-save-backups`: saves of one game and saves that the games of an emulator share.
- `desktop-settings`: the page "Emuladores".

## Impact

- New packages: `packages/emulation` (`gn.emulation`), the definitions and the rules without I/O; `packages/romhash`
  (`gn.romhash`), the program `gamenode-romhash` that makes the hashes.
- `packages/engine`, `packages/contract`, `packages/library`, `packages/account`, `packages/store` (one migration for each
  phase that needs one), `packages/os` (arguments of a process on Windows and Linux), `packages/plugin` (the reserved id),
  `packages/views`, `packages/i18n`, `packages/uikit` (icons), `packages/mock`, `packages/devtool`.
- New C code from others, only in the hash program: the hash part of rcheevos (MIT), libchdr (BSD) with its zstd, and bzip2 (BSD
  style). The LZMA SDK is in `packages/os` already.
- **The GameNode server** (`game-node-server`, another repository) changes as part of this change, in its own pull request: two new
  requests in `src/sync/retroachievements`, and the rule that counts the time once where `src/playtime`
  writes it. No reader changes. The website and the mobile apps need no change.
- Guides: `docs/emulators.md` and `docs/retroachievements-wire-contract.md` (new), `docs/playtime-wire-contract.md`,
  `docs/development.md`, `docs/plugins.md`, `docs/windows-verification.md`, `docs/linux-verification.md`.
- No change of the plugin messages.
