# Achievements of DRM-free games

A DRM-free game has no store that tells its achievements. Some of these games still record them in files on the computer, because the
program that answers in place of the store writes them. The extension `gn.local_achievements` (`packages/plugin_local_achievements`) finds
and reads these files. It never writes, and it never changes a game. Most DRM-free games record nothing, and the app then shows nothing.

The format of the questions is in [plugins.md](plugins.md#local-achievements). What leaves the computer is in [privacy.md](privacy.md).

## Known places

`{id}` is the store id of the game. *Checked* says how we know that the row is right.

Places with the id of Steam. The Windows places also hold for a Windows game in a prefix.

| Folder of the game | Below | Achievement file in it | Source |
|---|---|---|---|
| `GSE Saves/{id}` | Roaming application data; for a Linux game `$XDG_DATA_HOME` or `~/.local/share` | `achievements.json`, also one folder deeper | [gbe_fork, guide](https://github.com/Detanup01/gbe_fork/blob/HEAD/post_build/README.release.md) (LGPL-3.0) |
| `Goldberg SteamEmu Saves/{id}` | The same | The same | The same guide: the name before the fork |
| `Steam/CODEX/{id}` | Public documents, roaming | `achievements.ini` | [Achievement Watcher](https://github.com/xan105/Achievement-Watcher/blob/HEAD/app/parser/steam.js) (LGPL-3.0), [Accolade](https://github.com/NotSerigne/Accolade) (MIT) |
| `Steam/RUNE/{id}` | Public documents | `achievements.ini` | Accolade |
| `OnlineFix/{id}` | Public documents | `Stats/Achievements.ini`, `Achievements.ini` | Accolade |
| `EMPRESS/remote/{id}` | Roaming | `achievements.json` | Achievement Watcher |
| `EMPRESS/{id}` | Public documents | `remote/{id}/achievements.json` | Achievement Watcher, Accolade |
| `RLD!/{id}` | Program data | `achievements.ini` | Achievement Watcher |
| `Steam/RLD!/{id}`, `Steam/Player/{id}`, `Steam/dodi/{id}` | Program data | `stats/achievements.ini` | None cited |
| `SKIDROW/{id}` | Documents, local application data | `SteamEmu/UserStats/achiev.ini` | Achievement Watcher |
| `Player/{id}` | Documents | `SteamEmu/UserStats/achiev.ini` | None cited |
| `CreamAPI/{id}` | Roaming | `stats/CreamAPI.Achievements.cfg` | Achievement Watcher, Accolade |
| `SmartSteamEmu/{id}` | Roaming | `User/Achievements.ini`, `User/stats.bin` | Achievement Watcher, Accolade |
| `RLE/{id}`, `.1911/{id}` | Roaming | `achievements.ini`; `achievement` | None cited |
| `anadius/LSX emu/achievement_watcher/{id}` | Local application data | `achievements.ini` | None cited |

Places with another id, for Windows games. No source is cited for them.

| Folder of the game | Below | File | Where the id comes from |
|---|---|---|---|
| `NemirtingasGalaxyEmu/*/{id}` | Roaming | `achievements.json` | `goggame-*.info` in the game folder, or GameNode's id for GOG |
| `UniverseLAN/{id}` | Local application data | `UniverseLANData/Achievements.ini` | The same |
| `NemirtingasEpicEmu/*/{id}` | Roaming, or the `SavePath` of `NemirtingasEpicEmu.json` when it is inside the game folder | `achievements.json` | The namespace in `.egstore/*.mancpn`, or GameNode's id |
| `Epic/RUNE/{name}` | Public documents | `achievements.ini` | `AppName` in `epic_emu.ini` |
| `Goldberg UplayEmu Saves/*`, `R1 UplayEmu Saves/*` | Roaming | `achievements.json` | None: the file must have every code of `achievements_schema.json` in the game folder. This folder is read, but it is not in the copies, because another computer could not know it |

`*` is the folder of a user. In the folder of a Windows game, these places are known too: `user_stats.ini`, `SteamData/user_stats.ini`,
`3DMGAME/*`, `Profile/*/Stats` and `UniverseLANData`.

**Checked.** Only `GSE Saves` was checked with files of a program (our own, on Linux and in a Wine prefix, and one game with Proton; not on native Windows). Every other row is
*not confirmed*: the tests use samples written by hand.

## Saves in the same folders

A game that writes its own files keeps its usual place. A game that saves through the cloud functions of a store writes into the folder of the
table instead, for example `GSE Saves/{id}/remote`. So the copies of the saves of a DRM-free game take each folder of the table with everything
in it ([cloud saves](cloud-saves.md#achievement-files)). The list of save folders of the app does not have these places.

Beside the library of the game, the folder `steam_settings` can change this:

| File | What the app takes from it |
|---|---|
| `steam_appid.txt` | The store id |
| `configs.user.ini`: `saves_folder_name`, `local_save_path` | Another name or place of the folder. The app follows it only to a place inside the game folder or below a known place |
| `achievements.json` | The full list with names, descriptions and pictures. The app uses it only when the store of the id gives no list, or one without an unlocked achievement ([example](https://github.com/Detanup01/gbe_fork/blob/HEAD/post_build/steam_settings.EXAMPLE/achievements_EXAMPLE.json)) |

The app also looks in the game folder for files with the names `achievements.json`, `achievements.ini`, `achievements.bin`, `achiev.ini` and `user_stats.ini`:
at most 5 levels, 1,000 folders and 2 seconds, without links.

## Layouts

The content of a file decides its layout, not its name.

| Layout | Flag and time | Full list | Source | Checked |
|---|---|---|---|---|
| JSON object by code | `earned`, `earned_time` in seconds | No, but the list beside the library has it | gbe_fork, as above | Files of our own program |
| JSON list | `achieved` or `unlocked`, `UnlockTime` in seconds; with `displayName` and no flag it is the full list | With names | The example of gbe_fork for the full list; [Achievement Watcher](https://github.com/xan105/Achievement-Watcher/blob/HEAD/app/parser/steam.js) (LGPL-3.0) for the progress | Full list: yes. Progress: *not confirmed* |
| INI, one section for each achievement | `Achieved`, `HaveAchieved` or `Unlocked`; `UnlockTime`, `HaveAchievedTime`, `TimeUnlocked` or `Timestamp` in seconds | No | Achievement Watcher; Accolade | *Not confirmed* |
| The same with hexadecimal numbers | `State=01000000`, `Time` in four bytes, the lowest first | No | Achievement Watcher | *Not confirmed* |
| INI, one list of codes | `CODE=1`, `CODE=1@time`, `CODE=1@…@time`, `CODE=unlocked` | No | Accolade | *Not confirmed* |
| INI, one list with braces | `"CODE" = {unlocked = true, time = 1700000000}` | No | Accolade | *Not confirmed* |
| INI, two lists | `[State]` with `CODE=0101`, `[Time]` in four hexadecimal bytes | No | None cited | *Not confirmed* |
| Table of bytes | The number of rows, then 24 bytes each: CRC-32 of the code at 0, time at 8, flag at 20 | No; the CRC-32 finds the code in a list | Achievement Watcher; Accolade | *Not confirmed* |
| JSON with a time and no flag | `unlock_time` or `UnlockTime` above 0. Only in a known place | No | None cited | *Not confirmed* |
| Lines | `CODE 1 time`. Only in a known place | No | None cited | *Not confirmed* |

A file has at most 4 MiB. The text is UTF-8, or UTF-16. A time in milliseconds, or with only its first seven
digits, is corrected. A time before 2000 or in the future counts as no time.

*Not confirmed* means that a public text describes it, but no file of a real program was read. A note for users must not promise it.
No code or text of these projects is in this repository. The samples of the tests are written by hand.

## What the app does not do

- It names no group or program on a screen. The names above are only names of folders, and a row says nothing about where a game comes from.
- It does not unlock an achievement, write a file of a game or enter its process.
- It does not read achievements out of the save file of one game.

A new place is a row in `packages/plugin_local_achievements/places.blood` and a row above.

## How the files of the first table were made

On 2026-12-30, outside this repository, a small C program of ours loaded the released library of gbe_fork with the made-up id 990001, unlocked
two achievements through the exported functions and ended. It ran on Linux (CachyOS) and, as a Windows program, in a Wine prefix. Both
wrote `{"TEST_ACH_01":{"earned":true,"earned_time":1798670257},…}` below `GSE Saves/990001`. No game was used.
