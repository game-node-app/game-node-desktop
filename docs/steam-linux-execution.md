# Steam Linux execution facts

GameNode reports, for every installed Steam game on Linux, whether it runs natively, through
Proton, or through another compatibility tool (`compat`), along with whether the choice is Steam's
default or a per-game override, the installed tool build version, and any pending build switch.
Scans read the local Steam client without writing Steam files or using the network. When the user
explicitly chooses a compatibility tool in the detail pane, the Steam plugin can update
`CompatToolMapping` in `config/config.vdf` atomically only while Steam is closed.

## Sources and precedence

All paths are under one Steam root (`~/.steam/steam`, `~/.local/share/Steam` or Flatpak Steam's
data folder). Each root is read once per scan.

| Fact | Source |
| --- | --- |
| Installed build platform | `userdata/<account>/config/compat.vdf`, `platform_overrides/<appid>.src` (`windows` or `linux`); the most recently used account wins |
| User tool choice | `config/config.vdf`, `InstallConfigStore/Software/Valve/Steam/CompatToolMapping/<appid>.name` and the `0` default |
| App platforms, launch options and depots | the appinfo cache (`appcache/appinfo/` shards or the single `appcache/appinfo.vdf`), `appinfo/common`, `appinfo/config/launch`, `appinfo/depots` |
| App default tool | the app's `appinfo/config/app_mappings` and `appinfo/extended/app_mappings` of app `891390` |
| Built-in tool names and aliases | `appinfo/extended/compat_tools` of app `891390` |
| Custom tool names & versions | `<steam root>/compatibilitytools.d`, `/usr/local/share/steam/compatibilitytools.d`, `/usr/share/steam/compatibilitytools.d`, and `$STEAM_EXTRA_COMPAT_TOOLS_PATHS` (`compatibilitytool.vdf`, `version`, `toolmanifest.vdf`) |
| Valve tool versions | `<library>/steamapps/appmanifest_<tool_appid>.acf` -> `<library>/steamapps/common/<installdir>/version` |
| Pending build switch | `appmanifest_<appid>.acf` `StateFlags` update/staging bits (`2 \| 256 \| 1024 \| 1048576`) or depot/override OS mismatch |
| Prefix version (last corroboration) | `<library>/steamapps/compatdata/<appid>/version` |

**Platform.** The first of these that is present and consistent wins: the `src` build platform in
`compat.vdf`; the applied tool's `from_oslist`; the installed depots whose `config.oslist` is known
and whose platform the app declares (shared, DLC-only and OS-less depots are ignored); the app's
declared Linux platform or Linux launch option when it has one, otherwise Windows. A Linux depot
alone is not a native build; it can be a server depot. A stale override that contradicts the
applied tool is reported as unknown.

The override does not count when the user chose no tool for the app (no `CompatToolMapping` entry
of its own), appinfo knows the app, and the installed depots that count are all of the other
platform. This happens when the user goes back from Proton to Steam's default: Steam installs the
other build at once, but removes the override only at the next start of the game. With depots of
both platforms, or with no depot that counts, the override still decides.

**Tool.** The user's `CompatToolMapping` entry wins, then the app's own `app_mappings` for the
installed platform, then `891390`'s mapping, then — for a Linux build — Steam Linux Runtime 1.0.
A Windows build with no mapping reports `proton` without inventing a version. A tool id is matched
case-insensitively and through the `compat_tools` aliases.

The scan reads only the Steam root's own `compatibilitytools.d`. A tool installed system-wide or
through `STEAM_EXTRA_COMPAT_TOOLS_PATHS` is still named by its sanitized mapping id, which for
custom tools is normally the tool's own name.

## Record fields

The scan (`packages/plugin_steam/compat.blood`) adds these facts on Linux, and only for facts it can establish:

| Field | Values |
| --- | --- |
| `execution` | `native`, `proton`, or `compat` (non-Proton compatibility tools such as Luxtorpeda or Boxtron) |
| `execution_tool` | The tool's proper name, such as `Proton 11.0-3`, `Proton-GE Latest`, `Luxtorpeda` or `Steam Linux Runtime 3.0`; never a path or a command line |
| `execution_short` | The native badge form, `<codename> <version>`, such as `sniper 3.0` or `scout 1.0`; omitted when either part is unknown |
| `execution_source` | `default` (Steam Play default / app mapping) or `user` (explicit per-game entry in `CompatToolMapping`) |
| `execution_version` | Installed build version string read from the tool's `version` file (or prefix `version` fallback) |
| `execution_pending` | `true` when Steam is downloading/staging a build update or the chosen tool disagrees with installed depots |
| `native_build` | `available` or `unavailable` |
| `windows_build` | `available` or `unavailable` |

A missing field means unknown. Values are trimmed, stripped of control characters and bounded to
120 characters. A native entry falls back to `execution_tool` when `execution_short` is absent.

## File format and bounds

Steam's appinfo cache is undocumented binary data, and the client writes it in one of two layouts.
Both carry the same per-app binary KeyValues, so the facts are identical.

- **Sharded** (`appcache/appinfo/appinfo_XX.vdf`, magic `0x0756442a`, version 1), which Steam writes
  now. Each shard has a 44-byte header, an entry table, a shared string table and the app bytes.
  An entry is a 16-byte prefix (app id, data offset, data size, tail length) followed by a tail of
  at least 64 bytes; some entries carry longer tails, so the reader advances by the length each
  entry declares. Each app's bytes start with a 20-byte SHA-1 of the rest. The reader walks every
  shard, reads strings and app bytes only for the wanted ids, and treats a shard it cannot parse
  as degraded while still using the others.
- **Single file** (`appcache/appinfo.vdf`, magic `0x07564429`), the older v41 layout, read when the
  shard folder is absent.

This reader parses only the installed app ids plus `891390`. It rejects a cache of another magic
or version, a file larger than 512 MiB, a string table larger than 64 MiB, an entry larger than
64 MiB, deeper nesting than 32 levels, more than 1024 shards, and lengths that overrun the file. A
rejected or malformed cache is not guessed at: the scan keeps the last facts it resolved for the
same installed game (in memory only), and a game that never had facts reports none. A later scan
that reads every source replaces or removes them.

The reference client on 2026-12-21 had already moved from the single file to the shard folder.

## Compatibility tool editing (`compat.list` / `compat.set`)

When the user opens the compatibility tool picker from the Execution section of a Steam game,
GameNode calls `compat.list` to discover installed Valve tools and custom tools across all
`compatibilitytools.d` directories and checks `<steam root>/steam.pid` + `/proc/<pid>` to see
whether Steam is running. Applying a selection calls `compat.set`, which refuses writes with
`client_running` while Steam is open (preventing Steam from overwriting `config.vdf` on exit).
When Steam is closed, `compat.set` performs a surgical byte-span edit of `CompatToolMapping` in
`config/config.vdf`, preserves all unrelated keys and comments verbatim, verifies the resulting
VDF parses with the exact requested mapping, writes `config/config.vdf.gamenode.bak`, atomically
replaces `config/config.vdf`, and triggers a library rescan.
