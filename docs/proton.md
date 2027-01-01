# Windows games on Linux

On Linux, GameNode starts a DRM-free Windows game with [Proton](https://github.com/ValveSoftware/Proton). Steam is not
needed. This page says what the app needs, where the files are, what is downloaded, and what it cannot do. The games of a
store start with the program of that store, as before.

## What you need

| Program | For | Without it |
|---|---|---|
| `python3` 3.10 or newer | Every start: the start program [umu-launcher](https://github.com/Open-Wine-Components/umu-launcher) is written in Python | Play says which package to install |
| User namespaces | The container of the Steam Runtime. Most distributions have them on | The start fails, and *Open log* shows why |
| `tar`, and `xz` for Proton-CachyOS | To install a version from *Settings > Compatibility* | The page names the missing program |
| `mangohud` | The [overlay](#mangohud) with FPS and hardware use | GameNode says that it is not installed. A game that GameNode starts opens without it |
| `gamemoderun` | Only for the option with this name | The option is off and says so |

umu-launcher 1.4.4 comes with the app (GPL-3.0; `licenses/umu-GPL-3.0.txt`). It is a separate program and not changed.

## How to use it

1. *Add DRM-free game*, and choose the `.exe`. It needs no permission to execute, but it must be a real Windows program.
2. *Settings > Compatibility*: choose the default version, or install one. *Automatic* lets umu download a version of its own.
3. Play. The first start of a game makes its prefix, and the first start of all downloads the Steam Runtime.

*Game settings* has the version of one game, and in its parts *Proton* and *Advanced* the prefix folder, variables, the way to [MangoHud](#mangohud), GameMode, the detailed
log, and the tools that run in the prefix: another `.exe`, `.msi` or `.bat`, the settings of Wine, and components of winetricks by name.

The details and the menus of a game open its prefix in the file manager. This also works for a store game whose plugin gives `wine_prefix`.

**A game that comes as an installer**: add the installer, play it, then use *Locate executable* and choose the installed game inside the
prefix. The game keeps its prefix.

## MangoHud

[MangoHud](https://github.com/flightlessmango/MangoHud) shows FPS, temperatures and hardware use over a game. GameNode does not install it: take the package `mangohud` of
your distribution. Tested with version 0.8.4.

- *Settings > Overlay* has the default profile. It can also use your own `~/.config/MangoHud/MangoHud.conf`, which GameNode never changes.
- *Overlay…* in the menu of a game, or its line in the details, has the setting of that game: off, the default profile, or its own profile. In a custom profile, *Copy from default* copies the default profile into it.
- A change of a profile reaches a running game in about half a second.

**Games that GameNode starts** (DRM-free games and emulators) need nothing else.

**Games of Steam, Heroic and Lutris** need *Activate* once for each game, because the store starts them. Close the store first: it writes its settings from memory. GameNode changes
only the game that you activate, and only its own part. It keeps a copy of the file next to it, with `.gamenode.bak` at the end of the name. A store in a Flatpak does not work yet.

| Store | File | What GameNode adds |
|---|---|---|
| Steam | `userdata/<account>/config/localconfig.vdf`, launch options of the game | `env GAMENODE_LAUNCH=1 MANGOHUD_CONFIGFILE="…"` and `MANGOHUD=1` (Windows game) or `mangohud` (native game), directly before `%command%` |
| Heroic | `GamesConfig/<game>.json` | The MangoHud switch of the game, and the variables `MANGOHUD_CONFIGFILE` and `GAMENODE_LAUNCH` |
| Lutris | `games/<game>.yml` | The MangoHud switch in `system`, and the same two variables in its `env` |

**To remove it**, choose *Off* and then *Remove from …* with the store closed. Do this before you uninstall GameNode or MangoHud. Without MangoHud, a native game of a
store does not start while the text is there.

**To remove it by hand** in Steam: open *Properties > General* of the game and delete the text from `env GAMENODE_LAUNCH=1` to just before `%command%`. Delete `%command%` too when nothing else is there.
In Heroic and Lutris, turn off the MangoHud switch of the game and delete the two variables.

**Online games**: some games with protection against cheats do not accept a program that draws over them. GameNode turns MangoHud on for no game by itself. Read the
rules of the game before you turn it on.

## Folders

| Folder | Contents |
|---|---|
| `~/.local/share/gamenode/prefixes/<id>` | The prefix of a game: its `C:` drive, registry and often its saves. Removing the game from the library does not delete it |
| `~/.local/share/gamenode/logs/proton/<id>.log` | The output of the last start of a game |
| `~/.local/share/gamenode/mangohud/` | One MangoHud file for each game that has it on. GameNode replaces changes that you make there |
| `~/.local/share/gamenode/umu/` | The copy of umu-launcher that starts the games |
| `~/.local/share/gamenode/proton/` | Versions from *Settings > Compatibility*, when no store shares a folder for them |
| `~/.local/share/Steam/compatibilitytools.d` | The same when Steam is there. Steam also uses these versions after it starts again |
| `~/.local/share/umu` | Files of umu-launcher: the Steam Runtime, 0.7 to 1.5 GB |

The list of versions also has those that come with Steam or the distribution, those of Heroic, and those in folders that you add. The app
changes nothing in these.

A game with a version that is gone does not start with another one: an older Proton can damage a prefix that a newer one changed.

## Versions

| Project | File |
|---|---|
| [GE-Proton](https://github.com/GloriousEggroll/proton-ge-custom) | `GE-Proton<version>-x86_64.tar.gz` |
| [Proton-CachyOS](https://github.com/CachyOS/proton-cachyos) | `proton-cachyos-<version>-slr-x86_64.tar.xz` |

A release is offered only when GitHub gives a SHA-256 for its file. The app downloads it into a hidden folder beside the versions, checks
size and hash, looks at every path in the archive, unpacks it, and gives the folder its name as the last step. A stopped installation
leaves no version. The hash protects against a damaged download, not against a bad release of the project.

Removing a version deletes only its folder. Prefixes and saves stay.

## What is downloaded

- `api.github.com` and the download servers of GitHub: the list of releases when *Settings > Compatibility* opens, at most once in ten minutes, and
  the version that you install.
- By umu-launcher at a start: the Steam Runtime from `repo.steampowered.com`, which it also checks for a newer one, and with *Automatic* a
  Proton from GitHub. Without a network it uses what is there.
- By winetricks: the components that you ask for, from the servers of their makers.

## Saves

A backup of such a game looks in its own prefix and in its folder. The registry of the prefix (`system.reg`, `user.reg`, `userdef.reg`) is in
the backup when the saves of the game are there. While a program runs in the prefix, nothing is copied or restored. A game of a store uses
the `wine_prefix` that its store plugin gives (for Steam, `steamapps/compatdata/<id>/pfx` of the library), when that is a full path to a
folder with `drive_c` in it. Programs in that prefix are seen by their `WINEPREFIX` and `STEAM_COMPAT_DATA_PATH` variables, also when
GameNode did not start them. A save folder on a removable disk below `/run/media/<user>/<disk>` is accepted.

Before a restore the selected copy is checked, and a damaged copy is refused. A copy from another prefix, or from a prefix that moved, is
restored into the present prefix: its files go to the `drive_c` of the present prefix, the registry files stay as they are, and the old
prefix is not changed. The window shows the new paths. A copy of the same prefix gets its registry back. Without a present prefix the window
asks you to start the game once.

The save folder cannot be the whole prefix. Its `dosdevices` folder has links to every drive, and the backup program would follow them through
the whole computer. Choose the folder of the saves in `drive_c`.

## Game tools

*Game tools* installs OptiScaler and MFG Unlocker (experimental) in the folder of a Windows game, as on Windows. A native Linux game cannot use them, so they are
not offered there. Both can be in one game, with different names.

A tool is a library beside the game, with the name of a library of Windows. Wine must take that file and not its own:

| Name | DRM-free game | Game of a store |
|---|---|---|
| `dxgi.dll` (the default of OptiScaler), `d3d12.dll`, `d3d11.dll`, `dinput8.dll` | Works | Works: Proton asks for these files itself |
| `version.dll` (the default of MFG Unlocker), `winmm.dll`, `dbghelp.dll`, `wininet.dll`, `winhttp.dll`, `xinput9_1_0.dll`, `dsound.dll` | Works: GameNode sets `WINEDLLOVERRIDES` at the start | You put the variable in the launch options of the game. The window shows the text to copy |

MFG Unlocker also gets the variable `PROTON_NVIDIA_NVCUDA=1`, whatever its name. Proton-CachyOS reads it and gives the game the CUDA library of NVIDIA;
Proton Experimental does not know it. The need for it comes from reports of users of the mod, not from its guide. GameNode sets it for a DRM-free game, and a
variable of yours with the same name wins.

For Steam, the text for OptiScaler as `winmm.dll` is `WINEDLLOVERRIDES="winmm=n,b" %command%`, and for MFG Unlocker as `version.dll`
`PROTON_NVIDIA_NVCUDA=1 WINEDLLOVERRIDES="version=n,b" %command%`. With several tools, the text has what all of them need. GameNode does not put this text there: only *Activate* in the window of [MangoHud](#mangohud) changes
the launch options, and it keeps this text. When you remove the tool, you can also remove the text.

A `WINEDLLOVERRIDES` in the variables of a DRM-free game stays, and what it says about a library wins.

Measured on 2026-12-28 with Proton Experimental 11.0-100 and a small Windows program that loads each library: without the variable only `dxgi` and
`d3d12` came from the folder of the game; with it, all seven did.
On 2026-12-29, also with Proton-CachyOS 11.0-20261204: `d3d11` and `dinput8` came from the folder of the game without the variable, `xinput9_1_0` and `dsound` only with it. `DXGI.DLL` was taken for `dxgi.dll`, so an installation replaces a file of
the game whatever its case. The program was found by its path in `/proc/<pid>/maps`, which is how GameNode knows that a game still runs.

## Limits

- Proton is not a sandbox. A Windows program can read your files, as a Linux program can.
- Play time is counted only for a start from GameNode. The same game from another launcher is not seen.
- A game that needs a kernel driver, such as some anti-cheat programs, does not work.

## How a game is known

All Windows programs run as a program of Wine, so the path in `/proc/<pid>/exe` says nothing. The app starts the game with the
variable `GAMENODE_GAME`, and every process of the start has it. The first argument tells the game from the rest. Measured on
2026-12-27 with GE-Proton11-20, GE-Proton10-34 and Proton-CachyOS 11.0:

| Process | Program file | First argument |
|---|---|---|
| umu, container, `proton` | `python3`, `srt-bwrap`, `pv-adverb` | Linux path |
| A Windows program in its first second | `wine-preloader`, `wine64-preloader` | `…/files/lib/wine/x86_64-unix/wine` |
| Services of Wine, `umu.exe`, `explorer.exe` | the same | `C:\windows\system32\…` |
| Helper of Proton | the same | `…\xalia\xalia.exe` |
| **The game** | the same | `S:\…\Game.exe`, `Z:\…` or `C:\Program Files\…` |

After the game ends, the rest ends in one or two seconds. The rules are in `packages/proton/marks.blood`. The variable `GAMENODE_PREFIX`
has a mark of the prefix, so that two games with one prefix protect each other. `GAMENODE_START` names one start, so that Cancel does not stop a newer one.
