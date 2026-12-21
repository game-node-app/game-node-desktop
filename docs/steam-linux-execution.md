# Steam Linux execution facts

GameNode reports, for every installed Steam game on Linux, whether it runs natively or through
Proton. The Steam provider derives the facts from the local Steam client and publishes them as
record fields. Nothing is guessed, nothing is written to Steam, and no network request is made.

## Sources and precedence

All paths are under one Steam root (`~/.steam/steam`, `~/.local/share/Steam` or Flatpak Steam's
data folder). Each root is read once per scan.

| Fact | Source |
| --- | --- |
| Installed build platform | `userdata/<account>/config/compat.vdf`, `platform_overrides/<appid>.src` (`windows` or `linux`); the most recently used account wins |
| User tool choice | `config/config.vdf`, `InstallConfigStore/Software/Valve/Steam/CompatToolMapping/<appid>.name` and the `0` default |
| App platforms, launch options and depots | the appinfo cache (`appcache/appinfo/` v42 shards or legacy `appcache/appinfo.vdf` v41), `appinfo/common`, `appinfo/config/launch`, `appinfo/depots` |
| App default tool | the app's `appinfo/config/app_mappings` and `appinfo/extended/app_mappings` of app `891390` |
| Built-in tool names and aliases | `appinfo/extended/compat_tools` of app `891390` |
| Custom tool names | `<steam root>/compatibilitytools.d/<tool>/compatibilitytool.vdf` |
| Prefix version (last corroboration) | `<library>/steamapps/compatdata/<appid>/version` |

**Platform.** The first of these that is present and consistent wins: the `src` build platform in
`compat.vdf`; the applied tool's `from_oslist`; the installed depots whose `config.oslist` is known
and whose platform the app declares (shared, DLC-only and OS-less depots are ignored); the app's
declared Linux platform or Linux launch option when it has one, otherwise Windows. A Linux depot
alone is not a native build; it can be a server depot. A stale override that contradicts the
applied tool is reported as unknown.

**Tool.** The user's `CompatToolMapping` entry wins, then the app's own `app_mappings` for the
installed platform, then `891390`'s mapping, then — for a Linux build — Steam Linux Runtime 1.0.
A Windows build with no mapping reports `proton` without inventing a version. A tool id is matched
case-insensitively and through the `compat_tools` aliases.

The scan reads only the Steam root's own `compatibilitytools.d`. A tool installed system-wide or
through `STEAM_EXTRA_COMPAT_TOOLS_PATHS` is still named by its sanitized mapping id, which for
custom tools is normally the tool's own name.

## Record fields

The scan adds these `DiscoveryRecord.fields` on Linux, and only for facts it can establish:

| Field | Values |
| --- | --- |
| `execution` | `native` or `proton` |
| `execution_tool` | The tool's proper name, such as `Proton 11.0-3`, `Proton-GE Latest` or `Steam Linux Runtime 3.0`; never a path or a command line |
| `execution_short` | The native badge form, `<codename> <version>`, such as `sniper 3.0` or `scout 1.0`; omitted when either part is unknown |
| `native_build` | `available` or `unavailable` |
| `windows_build` | `available` or `unavailable` |

A missing field means unknown. Values are trimmed, stripped of control characters and bounded to
120 characters. A native entry falls back to `execution_tool` when `execution_short` is absent.

## File format and bounds

Steam's appinfo cache is undocumented binary data. The reader supports two layouts:

- **Sharded v42** (`appcache/appinfo/appinfo_XX.vdf`, magic `0x0756442a`), which the current
  Steam client writes. Each shard has a 44-byte header, a length-prefixed app-entry table (each
  entry is a 16-byte prefix plus a variable tail, normally 80 bytes total), a shared string
  table and per-app blobs with a 20-byte SHA-1 prefix. The reader walks every shard's entries
  using their actual lengths, reads the string table and blobs only for installed app ids plus
  `891390`, and treats a malformed shard as degraded while still using the other shards.
- **Legacy v41** (`appcache/appinfo.vdf`, magic `0x07564429`), with a single file, a header string
  table and per-app binary KeyValues. The reader reads the string table once, seeks over entries
  it does not need, and parses only the installed app ids plus `891390`. It is used when the
  shard directory is absent.

Both readers reject an unsupported magic or version, a file larger than 512 MiB, a string table
larger than 64 MiB, an entry larger than 64 MiB, deeper nesting than 32 levels, and lengths that
overrun the file. A rejected or malformed cache is not guessed at: the scan keeps the last facts
it resolved for the same installed game (in memory only, for the plugin process's lifetime), and
a game that never had facts reports none. A later scan that reads every source replaces or
removes them.

Other versions of appinfo are treated as unsupported until the reader supports them. The Linux
acceptance run records the observed format; the reference client switched from v41 to v42 shards
on 2026-12-21.

## Playtime and tracking are separate

These fields describe how Steam *would* run the game. They do not start it, do not change Steam's
compatibility choice and do not affect process tracking or playtime. GameNode never writes
`config.vdf`, `compat.vdf` or any other Steam file.

## Acceptance

A real Steam install should be checked with a native game, a Proton game, a dual-build game, a
forced platform, a custom tool, a game that was never launched and an unreadable app cache. The
results are recorded in `docs/linux-verification.md`.
