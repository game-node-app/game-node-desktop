# Emulators and consoles

GameNode knows consoles and emulators as data. The engine and the screens have no rule for one named emulator. To add
one, change a file in `packages/emulation` and run:

```sh
scripts/gnb emulators           # checks the files and makes data.blood
scripts/gnb emulators --check   # the same check as in CI; writes nothing
scripts/gnb test gn.emulation
```

The program contains `data.blood`. It does not read the JSON files when it runs.

## A console: `consoles.json`

```json
{ "id": "snes", "name": "Super Nintendo", "folders": ["snes", "sfc"], "platform": 19,
  "catalog": ["Super Nintendo Entertainment System", "SNES"], "retroachievements": 3, "cartridges": ["sfc", "smc"] }
```

| Field | Meaning |
|---|---|
| `id` | The name in the database of the user. Never change it, and never use it again for another console |
| `name` | The name that the user sees |
| `folders` | Names of folders that mean this console. Take the short names of ES-DE. Capital letters, spaces and `-` do not count |
| `platform` | The id of the platform on GameNode. The play time goes there |
| `catalog` | The names and the abbreviations of the platform in the catalog search. A game matches when the search gives one of them |
| `retroachievements` | The id of the console on RetroAchievements. Leave it out when there is none |
| `cartridges` | The file formats that are a plain copy of a cartridge or a disk |

Some consoles share one platform here because RetroAchievements has one console for them, for example Neo Geo Pocket and
Neo Geo Pocket Color. So their play time counts once.

## An emulator: `emulators.json`

```json
{
  "id": "duckstation",
  "name": "DuckStation",
  "consoles": { "psx": ["chd", "cue"] },
  "windows": { "programs": ["duckstation-qt-*.exe"], "places": ["{programfiles}/DuckStation"], "arguments": ["-batch", "{game}"] },
  "linux": { "programs": ["duckstation-qt", "DuckStation*.AppImage"], "flatpak": ["org.duckstation.DuckStation"], "arguments": ["-batch", "{game}"] }
}
```

| Field | Meaning |
|---|---|
| `id` | The name in the database. The same rule as for a console |
| `consoles` | For each console, the file formats that this emulator opens |
| `programs` | File names of the program. `*` fits any text |
| `places` | Folders to search, besides the ones at the top of the file |
| `flatpak` | Ids of the Flatpak, only for Linux |
| `arguments` | One text for each argument. `{game}` must be there exactly once |
| `cores` | Only for an emulator with cores: `file` (the start of the file name, before `_libretro`), `name` and `consoles`. The first installed core is the default. The arguments then need `{core}` |
| `core_folders`, `flatpak_core_folders` | Folders with the cores |

The order of the emulators in the file is the order in which the app tries them.

A place can start with one of these names:

| Name | Folder |
|---|---|
| `{home}` | The folder of the user |
| `{path}` | Each folder in `PATH` |
| `{config}` | `XDG_CONFIG_HOME`, or `~/.config` |
| `{appdata}`, `{localappdata}` | The two folders for programs of the user on Windows |
| `{programfiles}`, `{programfiles86}` | The folders for programs on Windows |
| `{program}` | The folder of the emulator that was found, only for `core_folders` |

## File formats

When a console has a RetroAchievements id, `gamenode-romhash` must be able to read each listed format, so that a game gets
its achievements with every emulator. `scripts/gnb emulators` stops when it finds another format. The formats for discs and
archives are in `READABLE` in `packages/devtool/emulators.blood`. Add one there only together with its reader.

## Before a new emulator is done

Start one game with it on Windows and on Linux, and write the version and the result in
[windows-verification.md](windows-verification.md) and [linux-verification.md](linux-verification.md).

The facts come from the definitions of [Playnite](https://github.com/JosefNemec/Playnite) and the find rules of
[ES-DE](https://gitlab.com/es-de/emulationstation-de), both MIT. Their notices are in `licenses/`.
