# Design

## Context

See proposal.md for the reason. What shapes the approach:

- On Linux `gnos_inspect` and `gnos_programs` (`packages/os/shim/linux/files.c`) call a file a program when it has a permission
  to execute. A `.exe` from an archive often has none.
- `Desk.spawn(dir, args)` cannot set environment variables, and drops the output.
- `owner_of_exe` (`packages/engine/play.blood`) and `stopped` (`packages/engine/savework.blood`) compare `/proc/<pid>/exe` with the
  paths of the game. Under Proton that link names a program of Wine, so play is not counted and a **backup would run while
  the game is open**.
- `processes(rules)` already reads the environment of a process for the stores. Heroic is known by `HEROIC_APP_NAME`.
- Ludusavi 0.31.0 has `backup --wine-prefix <folder>`, where the folder has `drive_c`.
- No store name, address or rule may be in the engine (AGENTS.md).

## Goals / Non-Goals

**Goals:** one way to start, know and back up a Windows program; nothing that changes for native games; no work on the UI
thread; no cost for a library without Windows programs.

**Non-Goals:** a general runner system. There are two kinds, native and Proton, and the file tells which.

## Decisions

### D1. It extends the DRM-free provider

A Windows game on Linux is a `Registration` as before, with a second record for Proton. A plugin was considered: Proton is not
a store, the provider `manual` belongs to the app, and a plugin cannot start a program without a recipe that the user approves.

### D2. The file says how it runs

`FileFacts` gets `windows: bool`. On Linux a regular file is a Windows program when its name ends in `.exe`, in any case, and it
has the `MZ` and `PE` marks. Only files with that ending are opened, so the search of a folder stays cheap. Such a file is a program
without the permission to execute. A file with another ending keeps the present rule. A native program with the ending `.exe` is refused, because the name then also tells how the game starts. In a folder with both, discovery prefers the native
one. `.msi` and `.bat` are accepted only by "Run another program", not as a game.

### D3. umu starts the program, not the `proton` script

`umu-run` gives the Steam Runtime container that Proton is built for, applies protonfixes and does not need Steam. The script
`proton` alone would make us do all of that. Heroic uses umu too.

The zipapp of release 1.4.4 is staged like Ludusavi, with its SHA-256 fixed in `packaging/linux/`. The copy of the system is not
used, so that every user has the same version. Before a start the worker copies it to `<data>/umu/<version>/umu-run` when it is
missing or different. The app may be an AppImage: its mount goes away when GameNode quits, and Python reads a zipapp
late, so a running game must not depend on it.

### D4. The environment of a start

`Desk` gets `spawn_with(dir, args, env, log)`. `gn.proton` makes the list, as a pure function with tests:

| Variable | Value |
| --- | --- |
| `GAMENODE_GAME` | the id of the registration; only for the game itself |
| `GAMENODE_START` | what tells this start from another one of the same game; only for the game itself |
| `GAMENODE_PREFIX` | the first 16 hex digits of the SHA-256 of the path of the prefix; for the game and for every other program in the prefix |
| `WINEPREFIX` | the prefix of the game |
| `PROTONPATH` | the full path of the chosen version; not set for "Automatic" |
| `GAMEID`, `STORE` | `umu-default` and `none`: no fixes of one game are guessed |
| `MANGOHUD`, `MANGOHUD_CONFIGFILE` | `1` and the file of the game when MangoHud is on (change `configure-mangohud`, D4); a variable of the user with the same name wins |
| `PROTON_LOG`, `PROTON_LOG_DIR`, `UMU_LOG` | with the option "log" |

Arguments: `[gamemoderun,] umu-run, <program>, <arguments…>`. The user's variables come first and may not have a name of this table
(except the log names), `LD_LIBRARY_PATH` of the app, nor an invalid name; the editor refuses them. Values can be secrets:
they are never in the log of the app nor in a problem report.

### D5. Processes are known by the mark

The engine adds one `ProcessRule` of its own with the variable `GAMENODE_GAME`. It exists only while there is a registration of a
Windows program on Linux, and it is the first rule, so that no store claims the process. The mark also survives a restart of
GameNode during play, which a process id does not.

Measured on 2026-12-27 with GE-Proton11-20, GE-Proton10-34 and Proton-CachyOS 11.0: every process of a start has the mark, also in
the container. So umu, the container and the services of Wine have it too, and the program file is Wine's for all Windows programs.
What tells the game apart is its first argument: services are in `C:\windows\`, the helper of Proton is `xalia.exe`, the
loader of Wine has the path `…/files/bin/wine` (`dist/bin` in older versions) or `…-unix/wine` for some seconds before the game, and the
game has its own path. A new field `skip` of `ProcessRule` names the parts of a first argument that do not count. When the game
ends, the rest ends within two seconds.

The variable `GAMENODE_PREFIX` has a mark of the folder and not of the game, so that two games with one prefix protect each other.

A Windows registration is never known by a path on Linux. `local_learn` skips it, and the editor hides the lists of programs.
A game that the user starts with another launcher is therefore not counted; the page of the game says nothing false about it.

### D6. A start has states

`LaunchState` gets "preparing": from the start of umu until the first process of D5 is seen. The status bar then says that Proton
is being prepared and that the first start can download several hundred MB. Every start that ends before the game is
seen failed, also with exit code 0, because the user saw no game. The notice offers the log. When the log has the line of umu that its
runtime needs a connection, the notice says that instead. The folder of umu is no evidence: umu makes it before it looks at the network. Preparing has no time limit, because a slow network is not a failure. The user can cancel it. The container and each Windows program
make process groups of their own, so Cancel stops every process with the mark of this start (`GAMENODE_START`, `Desk.stop_marked`), not one group. For ten
seconds after a cancel, a program with the mark opens no session, because it is on its way out. A new start
of the game ends this time.

The output of umu goes to `<data>/logs/proton/<id>.log`. Each start replaces it. It is always written, because the
failure of a first start cannot be repeated with the option on. The option "log" adds the long log of Proton.

### D7. Which versions there are

A folder is a Proton version when it has the files `proton` and `toolmanifest.vdf`. The name comes from `compatibilitytool.vdf`,
else from the folder. The places are:

1. what the manifests of the stores name in a new field `compat_folders`, relative to their roots or absolute;
2. folders that the user adds.

```json
"compat_folders": [
  { "path": "compatibilitytools.d", "install": true },
  { "path": "steamapps/common" },
  { "path": "/usr/share/steam/compatibilitytools.d" }
]
```

`install` says that the app may add and remove versions there; `manage-proton-versions` uses it. Only plugins that come with the app
may have this field. The worker looks one level deep, when the page or the picker opens and before a start. Nothing is watched. A version that
the default or a game names is listed also when no searched folder has it, because Play can use it.

The choice is a full path. When it is missing, Play is refused and the user is asked to choose. The app never takes another one by
itself: an older Proton can damage a prefix that a newer one changed.

### D8. Prefixes

The default is `<data>/prefixes/<id>`. The worker creates it with permission 0700 at the first start. A folder that the user chooses is used as it
is, and may already be a prefix of another launcher. Two games may share one; then neither is changed or backed up while a program
runs in it. Removing a registration never deletes a prefix, because saves are often only there. The window that removes the game says where
it stays. A new default folder of prefixes was considered and is not needed now.

### D9. Installers

A game that comes as an installer needs no special flow: the user adds the installer, starts it, and then uses "Locate executable" to
choose the game inside the prefix. The registration keeps its id, so it keeps the prefix. When the program of an entry looks like an
installer (`is_maintenance`), the editor says this.

A `.msi` or `.bat` file is given to Wine as a path of Windows (`Z:\…`), because `msiexec` and `cmd` do not read a path of Linux.

### D10. Saves

`Exec` gets the prefix. The Ludusavi calls that read the present saves (preview and copy) add `--wine-prefix` when the game has one that exists. `stopped` asks for the
processes with the rule of `GAMENODE_PREFIX` and refuses while one is there. Without that listing it already fails safely with
`StopUnknown`. A restore writes to the places in the backup; a changed prefix is refused with an explanation, because Ludusavi would write
to the old one. Measured: when the rule of a game has registry keys,
0.31.0 copies the files `system.reg`, `user.reg` and `userdef.reg` of the prefix and lists them as files, so the registry is in the backup. The files
of the plan of a restore show whose prefix a backup belongs to; nothing more is stored.

Many DRM-free games have no known profile. For them the user chooses the folder of the saves, in the prefix or not, and the rule is the
folder itself. The former rule `folder/**` missed the files directly in the folder.

The checks of save paths refuse the data directory of the app, and the default prefixes are there. `safe_file_rule` opens only
`prefixes/<id>` of the game itself, and still checks each name below it.

### D11. The database

One migration:

- `local_game_proton`: `game_id` (key, refers to `local_games`), `proton_path` (NULL for the default), `prefix` (NULL for the default place),
  `mangohud`, `gamemode`, `long_log`. The change `configure-mangohud` moves `mangohud` to a table of its own (D8), and nothing reads this column any more.
- `local_game_variables`: `game_id`, `position`, `name`, `value`.
- `proton_settings`: one row, `default_path` (NULL for automatic).
- `proton_folders`: `path`, the folders that the user added.

`FRESH_SCHEMA` gets the same tables.

### D12. The library

The scan of the provider gives the fields `execution = "proton"` and `execution_tool` for these games, so the badge, the facet and
the section of the detail pane work as they are. The change action opens Game settings instead of the picker of the store. Native DRM-free games
on Linux report `native`, so that the facet is complete; on Windows nothing is reported.

### D13. winetricks

umu starts winetricks only with the names of components, not its window. So the editor has a field for them, such as
`vcrun2022 corefonts`. Only letters, digits and `_ = . + -` are taken, and no name may begin with `-`.

## Risks / Trade-offs

- **A new Proton names its services in another way** → a service would count as play until it ends, which it does with the game. The rule is data in
  `gn.proton`.
- **The first start is slow and looks stuck** → the state "preparing" (D6).
- **No Python 3, or no user namespaces** → a clear failure with the log; `docs/proton.md` has the packages.
- **umu checks for a newer runtime at a start** → without a network it uses the one that is there. Documented under Privacy.
- **GPL-3.0** → separate program, not changed, not linked. Licence text and source address go with the package.
- **A Windows program can read the files of the user** → Proton is not a sandbox. The guide says it; the app starts only what the user chose
  or what discovery recognised, as before.

## Migration Plan

The migration only adds tables. A `.exe` that a Linux user registered before, with the permission to execute, gets the default options and starts
with Proton from then on. An older version of the app refuses the newer database, as today.
