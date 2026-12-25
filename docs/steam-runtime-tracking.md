# Steam runtime tracking on Linux

On Linux every Steam game is launched through Steam Linux Runtime or Proton, so the executable
inside the game folder is not a reliable running signal: a Proton game runs as a Windows PE under
the Proton tool's `wine64-preloader`, and a native game runs under the runtime's entry point. The
game is identified from the **app id the launch wrapper and compatibility layer report**, not from
where the executable lives.

## What the process reports

Steam puts the app id in the environment of the whole launched tree. On a Proton run these keys
were present on every process — the `reaper`, `pv-adverb`, the `proton` loader, `wineserver`,
`winedevice.exe`, Steam's own `steam.exe`, helper executables and the game itself:

| Key | Example | Meaning |
| --- | --- | --- |
| `STEAM_COMPAT_APP_ID` | `2379780` | App id for the compatibility prefix |
| `SteamAppId` | `2379780` | App id Steam launched |
| `SteamGameId` | `2379780` | Game id Steam launched |
| `STEAM_COMPAT_DATA_PATH` | `.../steamapps/compatdata/2379780` | Prefix folder |
| `STEAM_COMPAT_TOOL_PATHS` | `.../Proton - Experimental:.../SteamLinuxRuntime_4` | Live tools, Proton first |

The `reaper` also carries `SteamLaunch AppId=<id>` on its command line.

## What the adapter reads

The rules come from `process_rules` in `packages/plugin_steam/plugin.json`;
`packages/os/shim/linux/desktop.c` only applies the rules that it gets, and names no store.
[docs/plugins.md](plugins.md) describes each field. The app id is read for **candidates only**:

- any executable whose path has `/steamapps/`, which covers the game and Wine processes in a Proton
  or runtime container, or `/Steam/steamrt`, which has the runtime that comes with the client (`paths`); or
- the wrapper executables `reaper`, `pv-adverb`, `srt-bwrap`, `srt-launcher-service`,
  `steam-runtime-supervisor`, `steam-runtime-launch-client`, `proton`, `wine-preloader`,
  `wine64-preloader`, `wineserver` and `winedevice.exe` (`programs`).

The rules count only while a Steam game is installed. A launcher whose rules have a higher `priority`,
such as Heroic or Lutris, wins when its rules find a game in the same process.

For a candidate it reads at most **64 KiB** of `/proc/<pid>/environ` and `/proc/<pid>/cmdline` and
takes the first match, in this order:

1. `STEAM_COMPAT_APP_ID`;
2. `SteamAppId`;
3. `SteamGameId`;
4. the last path segment of `STEAM_COMPAT_DATA_PATH` when it is all digits;
5. `AppId=` on a command line that also contains `SteamLaunch`.

An id must be non-empty, at most ten digits and contain nothing else. A process with no candidate
path, an unreadable file, an oversized read or no id reports `None` and is never guessed.

## Privacy

Only the numeric app id leaves the adapter. No other environment value, command-line argument,
prefix path, credential or user detail is retained, stored or logged. The 64 KiB read is bounded
and discarded after the id is extracted.

## How the tracker uses it

On Linux the app id identifies a Steam game; the executable and folder rules do not. DRM-free games keep
the executable rules. The code is in `packages/engine/play.blood`.
