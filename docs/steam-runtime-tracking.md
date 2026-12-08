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

`crates/platform/src/processes/linux.rs` fills `ProcessInfo.store_app` with
`StoreApp { source: "steam", id }` for **candidates only**:

- any executable under a `/steamapps/` tree, which covers the game and Wine processes in a Proton
  or runtime container; or
- the named wrapper executables `reaper`, `pv-adverb`, `srt-bwrap`, `srt-launcher-service`,
  `steam-runtime-supervisor`, `steam-runtime-launch-client`, `proton`, `wine-preloader`,
  `wine64-preloader`, `wineserver` and `winedevice.exe`.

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

`tracker::Entry` carries `provider`, `store_id` and `requires_app_id`. Steam entries on Linux set
`requires_app_id`, which means:

- a process marks the entry only when `ProcessInfo.store_app` equals the entry's
  `(provider, store_id)`;
- the executable/folder rule never identifies a Steam game on Linux;
- the process and each of its parents are checked, so a child without the id still attributes
  through the wrapper that has it.

Manual, DRM-free and other providers leave `requires_app_id` off and keep the existing
executable and policy rules.

## Checking a live run

With Steam open and a game running:

```sh
cargo test --locked -p gamenode-platform --lib live_steam_layer -- --ignored --nocapture
```

It prints each app id reported by the live process tree and fails when nothing is running.

On the reference install, Balatro (`2379780`) running through Proton Experimental inside Steam
Linux Runtime 4.0 was reported by 16 processes with the same id, while the stored entry still said
`Proton 9.0-203` — which is why tracking uses the live tree and not the saved facts.
