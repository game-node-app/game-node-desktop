# Design

## Context

See proposal.md for the reasons. These facts of the present code shape the approach:

- A provider plugin runs for one job and ends. It has no settings form, and the user approves each start target of a
  record once (`packages/library/machine.blood`). For 500 games that would be 500 questions.
- DRM-free games are a provider inside the engine (`packages/engine/local.blood`, id `manual`). The rules that make them
  Windows-only are not part of what emulated games need.
- `gn.os.Desk.spawn` returns the process id, and the job `.StartGame` drops it (`packages/engine/work.blood`).
- `attribute` (`packages/engine/play.blood`) gives a process to an entry by its path, by the process rules, or by its
  parents. Only the Linux shim can read the environment or the arguments of a process.
- The match dialog knows the platforms GameCube and Wii only (`packages/library/match.blood`).
- `Api.create_entry` and the measured counters always send platform 6, PC (`packages/account`).
- The achievements engine (`packages/engine/achievements.blood`) keeps a queue for each store and asks its plugin with the
  session of the store account.
- The save backups (`packages/engine/saves.blood`) belong to an owner id, and run on Windows only.
- The server has the RetroAchievements connection, the external category 1003, the platforms of its consoles, and one paced
  queue of about 1.3 requests a second for all users. It adds the play time of all sources of a game in many places,
  and the website adds the rows of the sources again by itself (D17).

## Goals / Non-Goals

**Goals:**

- A new emulator is a change of one data file.
- No process while there is no work, and no new work while the user has no game folder.
- Each phase is useful and complete without the next one.

**Non-Goals:**

- A general launcher framework, or scripts in the definitions.
- Knowledge of a game file beyond its hash.

## Decisions

### D1. Emulated games belong to the engine, not to a plugin

One provider `emulated` sits beside `manual`. The rule "stores are plugins" stays whole: an emulator has no account, no
catalog and no store. The page needs folders, a choice per console and per game, and repair of moved files, and these are
features of the app.

Rejected: a plugin for each emulator (programs, entries and code many times). One plugin for all emulators (no form, and
one approval for each game; both would need new messages with only one user).

### D2. Definitions are data, compiled into the app

`packages/emulation/emulators.json` and `consoles.json` are the sources. `scripts/gnb emulators` checks them and makes a
Blood file, as `texts` and `icons` do, and `--check` runs in CI. So the app reads no definition file at runtime, and a wrong
definition fails the build.

A definition has: `id`, `name`, `consoles` with the extensions of each, and for each system `programs` (file names, with
`*`), `places`, `flatpak` ids and `arguments` as a list with `{game}` and, with cores, `{core}`. `cores` maps a core file to
its name and consoles.

A console has: `id`, names in both languages when they differ, folder names (the short names that ES-DE and EmuDeck use),
the GameNode platform id, the platform abbreviations of the catalog search, and the RetroAchievements console id when it
has one. Phase 3 adds to an emulator its record of played time (D16) and its places for saves (D18).

The sources for the facts are the definitions of Playnite (MIT, Windows) and the find rules of ES-DE (MIT, Linux). Their
notices go to `licenses/`. The arguments that both name are the start point, and each one is run before it counts as done:

| Emulator | Arguments |
|---|---|
| RetroArch | `-L {core} {game}` |
| DuckStation | `-batch -fullscreen {game}` |
| PCSX2 | `-batch -fullscreen {game}` |
| PPSSPP | `--fullscreen {game}` |
| Dolphin | `-b -e {game}` |
| Ryujinx | `--fullscreen {game}` |
| Eden | `-f -g {game}` |
| Citron | `{game}` |

Rejected: reading the files of Playnite at runtime. Its patterns are regular expressions for Windows programs and say
nothing about Linux.

### D3. A package of rules without I/O

`gn.emulation` has the definitions, the title from a file name, the grouping of discs and tracks, the guess of a console,
the choice of the emulator and the argument list. All of it is tested without a disk. `packages/engine/emulation.blood`
has the state, and `packages/engine/emulationwork.blood` the search of programs and folders.

### D4. The search reads names, another program reads contents

A worker of the engine lists names and sizes, and reads `.cue`, `.gdi` and `.m3u` files up to 1 MiB. Names in these files
that leave the folder of the file are ignored. This is no parser of game images, so it needs no process of its own. The
contents are the work of D13.

### D5. One search for each scan

The folders are read with the existing library scan, which runs at the start, every 30 minutes and on demand. There is no
watch of the folders: sets of games are large and change seldom. One search has a limit of 50,000 files and 8 levels.

### D6. The identity is random, and the path is a fact

`emulated:<id>` has 16 random bytes. The path, the size and the title are columns. A missing file and one new file with the
same name, size and console are the same game. From phase 2 the hash is one more fact for this repair.

Rejected: an id from the path (a move loses the diary) and an id from the contents (hours of reading for large discs).

### D7. Which process is which game

There are two ways, in this order:

1. **The start.** `.StartGame` answers with the process id. The engine keeps `(pid, entry, moment of the start)`, and
   `attribute` asks this list first. The start time of the process must fit, because the system uses ids again. Children
   follow by the present walk over the parents.
2. **The arguments** (phase 3). The listing gives the arguments of processes whose file name fits an emulator of the user.
   An argument that is the full path of a game in the library names the game. Linux reads `/proc/<pid>/cmdline`; Windows asks
   `NtQueryInformationProcess` with `ProcessCommandLineInformation`, which works with the limited right that the listing
   already has. When the call fails, only the first way is left.

The second way also finds a run again after a restart of GameNode. Until phase 3 such a run ends at its last checkpoint.
The arguments of a process are read once. They stay in the worker: it gets the list of paths and answers with the entry, so
they reach neither the state nor the log. An emulated run closes ten seconds after its last process, as a DRM-free one.

Rejected: a mark in the environment of the started program. It works on Linux only, and does not help for other launchers.

### D8. Starting

The program and the arguments go to the system as a list, never as a line of text. Paths are absolute, so a file name
cannot be read as an option. The working folder is the one of the program.

- **AppImage:** the file itself is started. Its process runs from a temporary mount, so its path tells nothing; D7 does not
  need the path.
- **Flatpak:** `flatpak run --filesystem=<folder of the game>:ro <id> …`. The access is for this run. A task checks
  that `:ro` does not take away a wider access that the Flatpak has.

There is no question before the first start, unlike for the target of a plugin. The program is a known emulator that the
app found in a usual place, or a program that the user chose. The user also chose the folder.

### D9. Choice of the emulator

Game, then console, then the first available in the order of the data file. An explicit choice that is gone stops Play with
an action, because another emulator can have other saves.

### D10. Matching

A new emulated game waits in a queue for the present title search, one request at a time. The answer must
have one game with the same title and a platform of the console. An answer has 20 games at most, and half of the known titles have
more results, so an answer that is not complete also counts when its last game has another title: the search puts the same titles
first. Titles are compared by letters and digits, because `:` is not possible in a file name. The answer "none fits" is saved, so
that a restart does not ask again. The table of abbreviations of the consoles replaces the two fixed ones in
`match.blood`.

### D11. The platform goes with the wish

`Change` (`packages/library/outbox.blood`) gets the platforms of a new entry, in a table of its own, because an addition can
wait offline for days. An existing entry keeps its platforms, as today. An older saved change without platforms means PC.

### D12. Tables

Phase 1 has one migration with the next free number, now 12. These tables are for the computer and
not for an account, as the DRM-free ones:

| Table | Contents |
|---|---|
| `emulators` | id, definition or null, name, program or Flatpak id, chosen by the user or found |
| `emulator_arguments`, `emulator_consoles`, `emulator_extensions` | rows for an emulator of the user |
| `console_emulators` | console, emulator, core |
| `game_folders` | id, path, console, removed, time of the last whole search |
| `emulated_games` | id, folder, path below the folder, size, title, title by the user, console, removed, missing since |
| `emulated_game_emulators` | game, emulator, core |

Phase 2 adds the hash, the time of the file and the RetroAchievements id to `emulated_games`. Phase 3 adds the offers that the
user closed. The ids of the backups fit the present tables.

The matches of an account get a table like `local_game_matches`, and the platforms of D11 one like
`waiting_entry_collections`. A console in the database is the `id` of the data file; an id is never used again for
another console.

### D13. A program for the hashes

`gamenode-romhash` gets lines of JSON (`console`, `path`) on standard input and answers with a line each (`hash`, or
`unreadable`). The engine starts it when files wait, and closes the input after the last one. It has the hash part of
rcheevos, without its network and runtime parts, and the readers of D21.

These parsers read files from unknown sources in C, so they must not run in the process that has the sign-in. The program
gets no address, no token and no other file. The engine stops it after two minutes for one file, marks that file as
unreadable and starts again with the next one.

The hash, the size and the time of the file are saved, so each file is read once. Most consoles need little: a whole
cartridge file, or a few sectors of a disc.

Rejected: hashes in Blood. The rules are different for each console and change; the official library is what the emulators
use. A plugin: it would need a new kind of plugin with one member.

### D14. Tables of hashes and progress from the server

The server has the API key, so the two requests are made there, with the tasks of this change (D22). `docs/retroachievements-wire-contract.md` will have the
exact form:

| Request | Answer |
|---|---|
| `GET /v1/retroachievements/consoles/{id}/hashes` | `games`: `id`, `title`, `hashes`. With an `ETag`; 304 when nothing changed |
| `GET /v1/retroachievements/games/{id}/progress` | `account` (`id`, `name`), and for each achievement `id`, `name`, `description`, `points`, `iconUrl`, `globalPercentage`, `unlockedAt`; an empty list for a game without achievements |

- The server makes a table with `API_GetGameList` (`h=1`, `f=1`) at most once a day for a console, and only after somebody
  asked for it. When RetroAchievements does not answer, it gives the old table.
- Progress is one call for one game, through the paced queue that exists. The same question within a minute gets the same
  answer. When the queue is too long, the server answers 429 with `Retry-After`.
- 409 with `code: "not_connected"` tells that the account has no connection.
- Progress works by the RetroAchievements id, so it does not wait for the match with the catalog.

The app keeps the tables as files in its cache folder, not in the database: they are copies of public data, and the daily
copies of the database should not carry them. A worker looks up the hashes and drops the table; it does not stay in memory.

RetroAchievements itself tells the users of its API to keep this answer for long. The user decided that this covers a
cache on our server for the app.

Rejected: the API key of the user in the app (one more thing to set up). Sending the hashes to the server (it would learn
the whole collection).

### D15. Achievements of a source that is not a store

The queue in `achievements.blood` gets a source `emulated` whose question goes to the GameNode API and not to a plugin. It
has no import and no reconciliation, and asks for one game at a time. The id in the queue is the RetroAchievements id, so
two files of one game share a list. The owner of the cache is the GameNode account; the answer names the
RetroAchievements account (`accounts.retroachievements_account`), and another name deletes the lists. After a session the
question goes out twice, the second time 70 seconds later, because the server keeps an answer for a minute. After the user
opened the connections page, the app looks for the connection again for 15 minutes. Each achievement has its points.

The name and the image host of RetroAchievements, the category 1003 and the address of a game page are in
`packages/emulation` as data. The rule "no store in the engine" stays true in its sense: this is a source of the provider
that the app has itself.

### D16. Play time that RetroArch wrote down

RetroArch saves the played time of each game in `.lrtl` files (JSON with `runtime`), and this is on by default. The
definition names the settings file, and that file says where the records are. When RetroArch starts without a known game, a worker notes the values; after the exit it
reads them again. What grew becomes a session that ends at the exit. The sum is cut at the length of the run.

The files have only the name of the game file, without its folder. When two games in the library have this name, nothing is
recorded, except when the core of the file leaves one.

Rejected: the network commands of RetroArch. They are off by default, and we would have to change its settings.

### D17. Time counts once

The app sends the console as `platformId`, which the server takes already. The server gets one rule: for the same user, game
and platform, of the sources `desktop` and `retroachievements` only the larger total counts.

The rule is applied when the time is written, in one place (`PlaytimeService`), and not by the readers. The server already
keeps the raw counter of each source apart from the rows that are shown (`user_playtime_stream_state`), so nothing is lost:

- Only the source with the larger total has a row in `user_playtime`.
- The history grows only by what the larger total grew. So the recap and the last weeks are right without a rule of their
  own, and the first import of a new connection adds no time to a period.
- After a correction, a withdrawal or a move to another game, the other source gets its row back from its counters.

No query, list or statistic of the server changes, and neither do the website and the mobile apps.

Known limit: time in an emulator that is not signed in to RetroAchievements does not add to a larger RetroAchievements total
until the desktop total passes it.

Rejected: a condition in every reader. It was built first and repeated the rule in about twelve queries, each new query
could forget it, and it kept the library queries from using their indexes. Also rejected: a field that tells the app whether the server has the rule. The server is changed and deployed first (D22), so the field
would describe a state that never exists. Also rejected: a sum in each client, and holding the time back in the app when a
connection exists, because the app does not know whether the emulator was signed in.

### D18. Saves

A definition has places for saves, each for a game (`{name}`) or for the emulator:

| Emulator | Belongs to |
|---|---|
| RetroArch | the game: files with its name below the folder for saves, which `retroarch.cfg` can move |
| DuckStation, PCSX2 | the emulator: the memory cards |
| PPSSPP, Dolphin, Ryujinx, Eden, Citron | the emulator: its folder for saves |

The backup program gets every known place of an emulator, and those that exist count. `{documents}` goes to it as a mark, because
only the system knows that folder. The folders can move with the emulator or its settings, so the rule is made again before each
copy; its history and the choices of the user stay. A place that the user chose is never replaced. RetroArch has a list of the
ends of its save files, so that no save state is copied when both are in one folder.

The owner id of a backup is the entry key or `emulator:<id>`. The present jobs, history and recovery stay as they are; the
check "is it running" asks for the processes of the emulator, not for programs in the folder of the game.

The folders with a number for each game (PPSSPP, Switch) could be cut by game, but this needs the number from inside the
file. That is a later step, and the shared backup loses nothing.

### D19. Import proposes folders

An import never makes entries by itself. RetroArch playlists (`.lpl`) and the settings of ES-DE and EmuDeck give folders,
consoles, names and cores, and all go through the same dialog as a folder that the user chose. So there is one way in which
a game comes into the library, and one way to repair it.

A playlist gives the folder that has all its games. Its core becomes the choice for the console when the user has none, and its
names become titles, without their marks for region and revision. The page says which playlists stay out and why. A closed offer
is kept in `closed_offers`, and comes back only when the program uses another folder.

### D20. Arcade

An arcade file is known by its name, and the hash rule of RetroAchievements uses exactly this. So the table gives the title.
Arcade comes with phase 2 and not before, because without the table the library would show codes.

### D21. Every listed format has a hash

The rule is one for all emulators: when a console has a RetroAchievements id, each file format that the definitions list for
it can be read by `gamenode-romhash`. `scripts/gnb emulators --check` compares the two lists, so a format without a reader
fails the build. rcheevos makes the hash through functions for opening, reading and seeking a file. A reader is one more
implementation of these functions and shows the plain image, so the rules of the hash stay in one place.

| Files | Reader |
|---|---|
| plain cartridge files, `.iso`, `.gcm`, `.bin`/`.cue`, `.gdi`, `.img`/`.ccd`, `.mdf`/`.mds`, `.wad`; `.pbp` of PSP | rcheevos, with small additions for the track lists |
| `.zip`, `.7z` with a cartridge game | miniz and the LZMA SDK; the hash is that of the file inside, as in RetroArch |
| `.chd` | libchdr |
| `.cso`, `.zso`, `.ciso`, `.gz` | ours, with miniz; LZ4 blocks for `.zso`; saved positions for `.gz` |
| `.pbp` of PlayStation, `.ecm` | ours |
| `.gcz`, `.wbfs` | ours, with miniz |
| `.wia`, `.rvz` | ours, with zstd, the LZMA SDK and bzip2 |

**Why `.rvz` is needed.** RetroAchievements has GameCube and Wii, and Dolphin makes its hash from the disc and not from the file.
`.rvz` is the compressed format of Dolphin itself, so without a reader many games there would have no achievements while the same
games as `.iso` have them.

**How it works.** The format is described in `docs/WiaAndRvz.md` of Dolphin. A GameCube disc needs the groups of data and the
padding made from a seed. A Wii disc is harder: the file has its partitions decrypted and without their hashes, but the rule of
RetroAchievements reads up to 1,024 encrypted clusters of each partition. The reader makes the SHA-1 blocks again, applies
the exceptions in the file and encrypts with the partition key that the file has. No other key is needed. At most
32 MiB of a partition are made in this way.

**The cue, gdi and ccd readers are ours too.** The ones of rcheevos trust the text and can read past the end of a
damaged list. `disc.c` reads the lists with the same rules, and rcheevos gets tracks only.

**What the program answers.** One line of JSON for each file: `{"hash": "…"}`, or `{"unreadable": true}`. A question without a file
asks whether the program is ready, so a program that cannot start is not taken for a damaged file.

The code of Dolphin is GPL, so it is not copied; the readers come from the description of the format. Rejected: the library `nod`,
which has all these formats but would bring Rust into the build; and calling `dolphin-tool`, which not every installation has.

A console whose hash needs keys that the app does not have gets no RetroAchievements id. `.tgc`, `.nfs`, `.dol` and `.elf`
are not listed for Dolphin.

### D22. The server is part of this change

The tasks of group 1 are done in `game-node-server` when this change is applied, before the app sends the first emulated time.
The work starts from the current `origin/main` of that repository, in a worktree and branch of its own, and ends with a pull request
there. That pull request names this change and has the tests, the generated API description and the update of the server spec
`playtime-history`. The design stays here, so there is no second proposal.

The order is: pull request, review and merge by the maintainer, deploy, then the release of phase 1. The app is built and tested
against a local server with that branch and does not wait for the merge. The app gets no switch, no check of the server version and
no text for a server without the change. A request that fails is a failed request, as for every other part of the app.

## Phases

| Phase | Needs | Leaves for later |
|---|---|---|
| 1 | the server deployed (D22) | runs are lost at a restart (D7), no arcade, no achievements |
| 2 | phase 1 | games opened outside, saves |
| 3 | phase 1; the names from RetroAchievements help | |

The specs describe the state after phase 3. When a phase is released alone, the main specs get only its part.

## Risks / Trade-offs

- [The arguments of an emulator change] → The user can edit the start of a known emulator by adding it as another one, and
  a fix is one line of data.
- [A large set of games makes thousands of title searches] → One at a time, saved answers, a pause when the server asks.
- [File names that are no titles match nothing] → No wrong match is made, and the user can match by hand.
- [Time counts for the first game when the user changes the game inside the emulator] → The details say how time counts.
- [RetroAchievements limits the server] → One question for one game, no background reads, shared answers, and 429 that the app
  obeys. The number of requests is watched after the release of phase 2.
- [RetroAchievements objects to the table on our server] → The app works without it; the server switches one request off.
- [The reader for `.rvz` of Wii has a fault that gives a wrong hash] → A wrong hash is in no table, so the game is only unknown and
  never the wrong game. The tests compare with the plain image, and 12.1 with Dolphin.
- [A file parser in C has a fault] → Its own process without secrets; one bad file costs one start.
- [Reading files on a slow or network disk takes long] → One at a time, not during a game, and each file once.
- [`ProcessCommandLineInformation` is not promised for all versions of Windows] → Only an addition; without it the start (D7) still
  works.
- [A restore of shared memory cards changes other games] → The preview says it, and a recovery backup comes first.
- [The rule for the time touches the import of play time on the server] → It runs only for the two sources; tests cover both orders,
  corrections, withdrawals and moves, and a user without time from the desktop sees the same numbers.
- [The app is released before the server] → The release task of phase 1 checks the deployed server first.
- [The library grows by thousands of entries] → The memory is measured against docs/development.md with 5,000 games.

## Migration Plan

Each migration only adds tables and columns. An older version of the app does not open the newer database, as with every migration; the
copy from before the migration is the way back.

Order: the server (D22), then the phases of the app. The server change is safe without the app: until an app sends emulated time, no
game has both sources on one platform. Going back to an app without emulated games leaves totals on GameNode, which the server
still counts once.
