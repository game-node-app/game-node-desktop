# Design

## Context

The Steam provider is a bundled manifest (`providers/steam.toml`) plus the
`org.gamenode.plugin.steam-discovery` plugin. Its scanner (`crates/plugin-steam/src/discovery`)
reads the real filesystem on a blocking worker, finds each library folder in
`libraryfolders.vdf`, and returns one plain record per installed app
(`appmanifest_*.acf`, numeric app id, install folder present). The host stores records as
`StoredEntry` with free-form `fields`, and the library view builds `Row`/`DetailView` from those
entries.

Steam on Linux already knows how each game will run, because the client resolves a compatibility
tool per app from four sources (highest first): the user's per-app `CompatToolMapping`, a per-app
platform override, the app's SteamPlay mapping published in appinfo, and platform defaults. The
same appinfo cache also says which platforms an app publishes, which depots belong to each
platform, and the proper names of built-in compatibility tools. Custom tools declare their name in
`compatibilitytool.vdf`. Everything is local; nothing needs Valve's servers.

The library currently models no execution concept. `Row` carries provider, install state, match,
playtime and GameNode status; the filter model (`LibraryFilters`) has availability, store, match,
GameNode status, play history, release, added and favorites facets; the detail pane has sections
for GameNode, matching, achievements, "On this PC" and game tools. The list row is a fixed
geometry: checkbox, cover, title with a flag line, store, GameNode status, match, playtime, last
session and favorite.

Constraints from the repository:

- Scans, file reads and parsing never block the UI thread.
- The Steam provider owns Steam-specific knowledge; core must stay provider-agnostic.
- No network for provider scans, and no writes into the store's folders.
- The plugin's scan protocol (`DiscoveryRecord`: id, name, install_dir, fields, typed target) is a
  published compatibility surface; extending it would force a protocol and SDK revision.
- `gamenode-asset://`, Tailwind tokens, Mantine for complex controls and Tabler icons are the UI
  rules; component tests and the Vite mock are the preferred verification.

## Goals / Non-Goals

**Goals**

- Tell, for each installed Steam game on Linux, whether it runs natively or through Proton.
- Name the runtime/Proton tool actually in use, including a custom tool.
- Say whether the other build exists: native Linux availability for a Proton game, Windows
  availability (Proton possible) for a native game.
- Expose the distinction where it is useful: the list row, the grid cover, the detail pane and a
  filter facet.
- Degrade to "unknown" on missing, unreadable or unsupported data, without failing the scan.
- Stay offline, read-only, bounded in memory and independent of the plugin protocol.

**Non-Goals**

- Installing, downloading or managing Proton builds or Steam Linux Runtimes.
- Changing the compatibility choice from GameNode, or writing `config.vdf`/`compat.vdf`.
- Launching a game through a Proton wrapper chosen by GameNode; Play keeps using
  `steam://rungameid/<id>`.
- Matching Wine/Proton processes for playtime (the tracker's own milestone).
- ProtonDB scores, compatibility ratings or anti-cheat status.
- Non-Steam providers, macOS, or the Windows Steam build.

## Decisions

### D1. Everything comes from the local Steam client; nothing comes from the network

| Fact | Source |
| --- | --- |
| App platforms, depots and launch options | `appcache/appinfo.vdf` (`common.oslist`, `depots.<id>.config.oslist`, `config.launch.<n>.config.oslist`) |
| SteamPlay app mapping (app → tool, priority, platform) and tool definitions | `appinfo.vdf`, app `891390` "SteamPlay 2.0 Manifests" |
| Built-in tool proper name (for example "Proton 9.0", "Steam Linux Runtime 3.0 (sniper)") | `appinfo.vdf` entry of the tool app, `common.name` |
| User per-app tool and global default (`0`) | `config/config.vdf`, `InstallConfigStore/Software/Valve/Steam/CompatToolMapping` |
| Forced build platform | `userdata/<account>/config/compat.vdf`, `platform_overrides/<appid>/{dest,src}`; `src` is the installed build platform (best-effort; the Linux acceptance run records whether the current client writes it; the most recently used account wins, as in the playtime counter) |
| Custom tool proper name | `<steam root>/compatibilitytools.d/<tool>/compatibilitytool.vdf`, `compatibilitytools.<tool>.display_name`; a tool installed outside the root is named by its sanitized mapping id |
| Proton prefix version (corroboration) | `steamapps/compatdata/<appid>/version`, in the library that holds the game |

Rejected alternatives:

- *Public store `appdetails` API.* Rejected: it adds network use to a scan that works offline, it
  reports store platforms rather than the installed build, it cannot name the runtime, and it is
  rate-limited.
- *Only `config.vdf` + `compatdata`.* Rejected: a game never launched has no prefix, and the
  global Proton default applies only to apps without a Linux build, so the platform question
  cannot be answered without appinfo.
- *`logs/compat_log.txt` or `app_info_print` console output.* Rejected: stale, localized,
  user-dependent, and the console requires a running Steam with the console enabled.
- *A typed plugin-protocol field.* Rejected for this change: the existing `fields` map is the
  documented extension channel, and a new protobuf field would force a protocol version and SDK
  release for display-only data.

### D2. appinfo reader: streaming, version-gated, bounded

The reader targets the current binary layout (v41, magic `0x07564429`): a header with the string
table offset, per-app entries with app id, length and metadata, then the binary KeyValues blob
whose strings are deduplicated through the string table. It:

- reads the string table once (bounded), then streams entries with `Read + Seek`, parsing only the
  wanted app ids and skipping every other blob by seeking past its declared length;
- makes one pass per Steam root for the installed app ids plus `891390`; the `compat_tools`
  definitions in `891390` name built-in tools, so no second pass or hardcoded name table is needed;
- stops early when every wanted entry was found, and stops entirely when the file ends;
- caps the string table, each entry blob (64 MiB), nesting depth (32) and total bytes read
  (512 MiB) so a corrupt or hostile file cannot allocate without bound or spin forever;
- rejects a different magic, a truncated file or a length that overruns the file as *unsupported*
  and returns no facts, logging one warning per root without file contents.

One read serves every game of that root in the same scan. The scan keeps an in-memory last-known
fact map per Steam root: when a required source is unreadable or unsupported, the installed games
that already had facts keep them instead of losing the badge mid-session, and when every source is
readable the new facts replace the map (including removing facts that no longer apply). The map is
not persisted and does not survive a plugin restart. The file read itself is not cached separately;
if measurement shows a real cost, a later change can cache by file identity (size + modification
time).

The current client writes v41: on the reference machine both the native and Flatpak Steam roots
carry magic `0x07564429`. An older or newer layout is treated as unsupported and keeps the last
known facts.

Alternatives: adding a maintained crate that parses the whole cache as JSON. Rejected: it would
materialize hundreds of megabytes to read four fields per game, and the format is undocumented
and has changed before. A second alternative, parsing the text VDF cache under `config/`, does not
contain the platform data.

### D3. Resolution order

**Installed build platform**

1. `compat.vdf` `platform_overrides/<appid>.src` (`windows` or `linux`, the installed build
   platform) for the most recently used Steam account, when present and matching a build the app
   publishes.
2. The `from_oslist` of the tool selected in `CompatToolMapping/<appid>`, when the user chose one:
   a Proton tool means the Windows build and a runtime means the Linux build.
3. The installed depots: intersect the app manifest's `InstalledDepots` with
   `appinfo.depots.<depot>.config.oslist`, considering only platforms the app declares through
   `common.oslist` or a launch option. A game installed on Linux installs one platform's depots.
   Ignore shared depots (`sharedinstall`, `depotfromapp`, `SharedDepots`), DLC-only depots
   (`dlcappid`) and depots without an OS list: Steamworks Common Redistributables would otherwise
   make every native game look like a Windows install. If both platforms remain, prefer the
   platform override, then the Linux build.
4. The app's own data: `linux` when appinfo declares Linux in `common.oslist` or a Linux launch
   option, otherwise `windows`. A Linux depot alone is never treated as a native build.

If the `src` override and the applied tool disagree, the game is unknown rather than
misclassified; the same applies to a forced platform the app does not publish.

**Effective tool**

1. `CompatToolMapping/<appid>.name` from `config/config.vdf`.
2. The highest-priority appinfo `app_mappings` entry for the app and the installed platform.
3. For a Linux build, the native runtime default (`steamlinuxruntime`, Steam Linux Runtime 1.0);
   for a Windows build, the global `CompatToolMapping/0` default (Proton).
4. Nothing usable: unknown.

**Mode and names**

- Linux build → `native`, `execution_tool` is the runtime's proper name.
- Windows build → `proton`, `execution_tool` is the Proton tool's proper name.
- The tool id is resolved to a proper name through the Steam root's custom tool `display_name`,
  then the tool app's appinfo `common.name`, then the sanitized tool id from the mapping
  (`Proton-LayeredOverlay` stays as it is). Only when no id exists does a Proton tool report the
  mode without a name rather than an invented version. The scan reads the root's
  `compatibilitytools.d` only; a tool installed system-wide or through
  `STEAM_EXTRA_COMPAT_TOOLS_PATHS` is still named by its mapping id, which is usually the tool's
  own name. The `compatdata/<appid>/version` file is used only as a last corroboration when its
  value looks like a Proton build.
- Native entries also get a short badge form. It is `<codename> <version>`, derived from the tool
  id's codename (`steamlinuxruntime_sniper` → `sniper`) and the proper name's version
  (`Steam Linux Runtime 3.0 (sniper)` → `3.0`), so the badge reads `Native - sniper 3.0`. When
  either part is unknown the short form is omitted and the badge falls back to the proper name.
- Display names are trimmed, stripped of control characters and bounded to 120 characters before
  they are reported, because a custom `display_name` is user-controlled text.

**Build availability**

- `native_build` is `available` when appinfo publishes a Linux platform (`common.oslist`) or a
  Linux launch option, and `unavailable` only when appinfo was parsed for the app and publishes
  neither. A Linux depot alone is not a native build; it can be a server or optional depot.
  Unparsed data is unknown and the field is omitted.
- `windows_build` follows the same rule for Windows; `available` is what "also runs through
  Proton" means.

### D4. The record-field contract (no plugin protocol change)

The Steam scan adds these fields to `DiscoveryRecord.fields`, Linux only, and only for facts that
are known:

| Field | Values |
| --- | --- |
| `execution` | `native`, `proton` |
| `execution_tool` | The tool's proper name as Steam shows it, e.g. `Proton 9.0`, `GE-Proton9-25`, `Steam Linux Runtime 3.0 (sniper)`; never a path or command line |
| `execution_short` | The short badge form of a native runtime, e.g. `sniper 3.0`; optional, and the badge falls back to `execution_tool` |
| `native_build` | `available`, `unavailable` |
| `windows_build` | `available`, `unavailable` |

A missing field means unknown. Unknown values, extra fields, wrong casing or values from another
provider are ignored; they never fail a scan or a view build. The names are generic display facts,
documented in `docs/steam-linux-execution.md`, and the contract is shared by any future provider
that can report the same facts. Tool names are Steam's proper names and are not translated, like
provider names.

This keeps `plugin.proto` and the Rust SDK untouched; a third-party provider can opt in later
without a protocol release.

### D5. Core view: one optional value, parsed once

`crates/core/src/library/execution.rs` parses the fields into:

```rust
ExecutionView {
    mode: ExecutionMode,            // Native | Proton
    tool: Option<String>,           // proper name
    short: Option<String>,          // short native badge form, e.g. "sniper 3.0"
    native_build: Option<bool>,     // Some(true) available
    windows_build: Option<bool>,
}
```

`Row` gains `execution: Option<ExecutionView>` and `DetailView` reuses the row value, so the row,
the detail pane, the filter and the badge all read one parse of the same fields. A value with an
unknown mode yields `None`.

### D6. Filter facet

`LibraryFilters` gains `execution: Vec<ExecutionFilter>` (`Native`, `Proton`, `Unknown`), empty
meaning "any", serialized camelCase with `#[serde(default)]` so older layouts load with no
execution filter. `Unknown` matches entries without `execution` whose provider reports execution
on at least one other row; entries from providers that never report execution (Epic, DRM-free,
Windows Steam) are not swept in. Like the other alternatives facets, several values OR together
and the facet intersects the rest. Counts, chips, clearing, the filters button count and saved
views use the existing generic machinery; no per-facet code is added outside the facet's own
matching rule.

The facet is offered when at least one row loaded in the library reports execution. `Unknown` is
offered only when at least one row lacks facts while another has them, so a Windows-only or
non-Steam library shows no Execution section at all.

### D7. Badge and detail copy

- **List row and grid card.** A compact neutral pill joins the row's flag line, before the
  installed/shared/hidden flags, and overlays the bottom-left of a grid cover on a translucent
  surface that keeps the art readable:
  - Native: `Native - <short>` (localized), e.g. `Native - sniper 3.0` or `Native - scout 1.0`;
    when the short form is unknown it falls back to the proper name. The proper name
    (`Steam Linux Runtime 3.0 (sniper)`) is the tooltip, the accessible label and the detail line.
  - Proton: the `execution_tool` name (`Proton 9.0`, `GE-Proton9-25`), and `Proton` when the tool
    name is unknown.
  - A Proton row whose entry also has a native build adds a green `Native build available` hint
    in the same flag line. It is informational and does not change Play.
  Long names truncate; the column geometry is unchanged and the badge never hides another
  indicator. On a tile the title stays below the cover and the badge never covers the title.
- **Detail section.** A new "Execution" section, placed with the other "On this PC"-style
  sections, is shown only for an entry that reports execution; facts that are unknown are omitted
  rather than guessed, and an entry without facts shows no section (the facet's Unknown finds it).
  It shows:
  - Native: `Native · Steam Linux Runtime 3.0 (sniper)`, plus "A Windows build is also available,
    so this game can be tried through Proton" when `windows_build`.
  - Proton: `Proton · Proton 9.0`, plus "A native Linux build is available" when
    `native_build`, and the hint that the choice lives in Steam's Properties → Compatibility.
- **Open in Steam.** When the provider declares a `details` action, the section shows a secondary
  action that opens it, so the user can change the choice. The button is disabled with a reason
  while unavailable, and the copy says GameNode does not change the setting itself.
- All copy is translated to en and pt-BR; the tool names and runtime names inside it are not.

### D8. Optional `details` provider action

`Manifest` gains `details: Option<UriAction>`, validated exactly like `launch` and `install`
(same shape, placeholders, scheme preserved, no shell). `details` is URI-only: a manifest that
declares an executable details action is rejected, like any other executable action outside the
bundled manual provider. `Provider` gains `details_uri(record)` using the existing `Template` fill
and percent-encoding. The action is opened through the same `UriAction`/`UriOpener` path as Play
and Install and the existing detail-pane progress and error reporting: an `open_entry` call with
`LaunchKind::Details` fills the provider's details template and opens it. The plugin-host
`open_entry(entry_key, install: bool)` is unchanged because only the bundled Steam manifest needs
details and plugins do not.

`providers/steam.toml` declares `details = { uri = "steam://nav/games/details/{id}" }`. This is
the game page in the Steam library, from which Properties → Compatibility is one click away;
Steam has no documented URI for the properties dialog itself, so the UI copy says "the game page
in Steam" rather than promising the dialog.

### D9. Failure behavior stays local and additive

- Missing or unreadable appinfo: the last successful facts for installed games are kept; a game
  that never had facts reports none. The games still scan and appear.
- A malformed `config.vdf` or `compat.vdf`: its mapping is ignored, appinfo defaults still apply.
- A custom tool with a bad `compatibilitytool.vdf`: ignored, the built-in name is used when one
  exists.
- A stale mapping to a tool not installed: the mapping is reported as configured (it is what
  Steam would try) with the name when known; no build availability is inferred from it.
- Steam rewriting files during a read: the read fails or is stale for that scan; the next scan
  refreshes the facts. No retry loop.
- Several Steam roots (native and Flatpak) sharing a library: each record is resolved from the
  root whose scan produced it; a duplicated app id keeps the first root, as the scanner already
  picks the first record.

## Risks / Trade-offs

- **Undocumented file format.** Valve has changed `appinfo.vdf` before. The version gate keeps
  GameNode correct but unknown until the reader supports a new layout; the acceptance doc records
  the supported magic and the fallback. Mitigation: a fixture-driven reader, explicit version
  tests, and an "unknown" outcome that is user-visible.
- **Read cost.** A large cache is read on every scan. Mitigation: streaming with early exit, a
  bounded budget, no full buffering, worker-thread execution, and a documented measurement step.
  A future cache is possible without changing the public facts.
- **Interpretation drift.** Steam's resolver also weighs tool priorities and per-platform configs
  in ways not fully documented. GameNode reports what the local files say, and marks a
  contradiction (mapping to a build the app does not publish) as unknown instead of guessing.
- **Product names are English.** "Proton 9.0" and runtime codenames are proper names; the
  surrounding copy is translated.
- **Two Steam installations.** A shared library can be listed by both; the first root wins, and
  its app cache is what the row reflects.

## Migration Plan

- No database migration: facts live in the existing `StoredEntry.fields`, and the filter adds a
  serde-defaulted field to the existing layout/saved-view JSON. An older build reading a newer
  layout ignores the unknown filter key; a newer build reading an older layout starts with no
  execution filter.
- An existing library shows no badges until the next scan; the UI adds no placeholder.
- `providers/steam.toml` changes are additive; a build without the `details` field still loads it
  only if the field is parsed, so the manifest change and the code ship together.

## Testing Strategy

- **Plugin.** Fixture-built appinfo v41 files (native-only, Windows-only, dual-build, custom tool,
  default mapping, forced platform, unsupported magic, truncated, overrunning lengths) plus
  `config.vdf`, `compat.vdf`, `compatibilitytool.vdf` and `compatdata` fixtures; assert the exact
  fields and that no field appears for unknown data; assert the scan still returns games when every
  auxiliary file is unreadable; assert reads stay within the budget and never use the network. Unit
  tests live beside the reader with `MemoryFiles` extended for binary reads.
- **Core.** Field parsing (valid, unknown, conflicting, absent), `Row`/`DetailView` projection,
  facet matching, counts, chips, layout round-trip, saved-view round-trip and older-layout load.
  Manifest `details` validation and filling, including a missing field and a changed scheme.
- **App.** Opening details uses the provider template, keeps Play/Install unchanged, reports a
  missing handler, and never starts a process for a non-manual provider.
- **UI.** List and grid badges for native, Proton, custom tool and absent; the native-build hint;
  tooltip/accessible label; the detail section for native and Proton with no section when facts
  are absent; facet options, counts, chips, clearing and restoration; mock fixtures under the
  Linux platform; en/pt-BR key parity. Vitest plus the Vite preview for the visual check.
- **Acceptance.** The Linux checklist in `docs/steam-acceptance.md` is run on a real Steam install
  with a native game, a Proton game, a dual-build game and a custom tool, and recorded in
  `docs/linux-verification.md`.
