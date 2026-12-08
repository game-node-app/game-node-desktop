# Proposal

## Why

On Linux every installed Steam game runs either natively (inside a Steam Linux Runtime such as
sniper) or through Proton, and the two can behave very differently: performance, overlays, DRM,
anti-cheat and saves all depend on it. The GameNode library shows a Steam game exactly like any
other entry. Nothing says whether it is native, which Linux runtime it uses, which Proton version
is configured, or whether the other build exists. Learning that today means opening Steam's
Properties → Compatibility per game, reading the launch log, or keeping the list in your head.
The library also cannot answer the question the distinction exists for: *which of my games run
natively, and which can?*

The information is already on disk. Steam keeps it in local files: the app cache
(`appcache/appinfo.vdf`) records the platforms, depots and SteamPlay tool mappings and the proper
names of the compatibility tools; `config/config.vdf` records the user's per-app compatibility
choice and the global default; a per-user `config/compat.vdf` records a forced build platform;
`compatibilitytools.d` declares custom tools such as GE-Proton; and
`steamapps/compatdata/<appid>/version` names the prefix's Proton build. Reading them needs no
network, no Valve account and no change to the user's Steam configuration.

Concrete cases this must explain:

- Baldur's Gate 3 has both a native Linux build and a Windows build. A Proton row must say which
  Proton tool is in use and that a native build is available.
- A native game such as Dota 2 must name the Steam Linux Runtime it runs in, and say whether it
  can also run through Proton when a Windows build exists.
- A game forced to a custom tool (for example a GE-Proton build that works around a transparency
  bug) must show that tool, not a generic "Proton".

## What Changes

- **Steam scan reports execution facts (Linux only).** For every installed Steam game the scan
  resolves the installed build platform, the effective compatibility tool or Linux runtime with
  its precedence, the tool's display name, and whether native Linux and Windows builds exist.
  Facts travel as documented record fields; a fact that cannot be established keeps the last
  value resolved in this session (unknown on a first scan).
- **Offline, bounded, read-only appinfo reader.** A new streaming reader for the current binary
  `appcache/appinfo.vdf` layout (v41). Other versions, unreadable files and malformed entries keep
  the last known facts (or unknown on a first scan), never a failed scan. No network, no writes
  to Steam files, no plugin protocol change, no new dependency.
- **List and grid badges.** A list row or cover card whose entry reports execution shows a compact
  badge. Native entries read "Native - <runtime> <version>" (for example "Native - sniper 3.0";
  the proper name stays in the tooltip and the detail section); Proton entries show the tool's
  name (for example "Proton 9.0" or "GE-Proton9-25"), falling back to "Proton". A Proton entry
  that also has a native Linux build shows a "Native build available" hint in its list row. No
  facts means no badge; installed, running, shared, favorite and hidden indicators keep their
  place, and the grid badge overlays the cover without hiding its title.
- **Execution facet.** The filter popover gains an Execution facet with Native and Proton (plus
  Unknown when some entries lack facts), with faceted counts, active-filter chips, clearing and
  persistence together with the other filters and saved views. It appears only when at least one
  loaded entry reports execution, so Windows and non-Steam libraries are unchanged.
- **Detail-pane section.** A new execution section shows the mode, the tool and version, the
  native runtime for native entries, and cross-build availability: a Proton entry with a native
  build says one is available; a native entry with a Windows build says it can also run through
  Proton. When the local Steam data cannot be read, the section explains that instead of guessing.
- **Open in Steam.** A provider manifest may declare one optional `details` URI action. Steam
  declares `steam://nav/games/details/{id}`, and the execution section offers "Open in Steam" so
  the user can change the choice in Steam's Properties → Compatibility. The URI is filled and
  opened through the existing provider-template path, never a shell; GameNode never writes
  Steam's configuration.
- **Documentation and acceptance.** A `docs/steam-linux-execution.md` contract documents the files
  read, the precedence, the field names, the supported appinfo version, the read bounds and the
  failure behavior. `docs/steam-acceptance.md` gains a Linux checklist: native, Proton, a
  dual-build game, a forced platform, a custom tool, and unreadable data.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-providers`: adds the Steam Linux execution-facts requirement (local files, precedence,
  reported fields, read-only/offline behavior and unknown fallbacks) and the optional `details`
  URI action with the same template and validation rules as launch and install.
- `desktop-library`: shows the execution badge in list rows and grid cards, including the
  native-build hint for Proton rows, adds the Execution filter facet with its counts, chips and
  persistence, and adds the execution section and "Open in Steam" action to the detail pane.

`desktop-library` is being restructured by `redesign-desktop-library`, which is implemented but
not archived. This change archives **after** it, so its requirements build on the redesigned view,
and its deltas add separate requirements instead of rewriting the redesigned blocks. Until then
the main spec still carries the older wording. `desktop-providers` has no pending change touching
the Steam scan requirements.

**Next change.** `fix-steam-linux-runtime-tracking` is queued after this one. Its proposal records
why a running game is reported as the Steam Linux Runtime or Proton and why those tools appear in
the library as games. Its design, specs and tasks are intentionally left for the next planning
session, once this change's field contract is settled.

## Impact

- `crates/plugin-steam/src/discovery`: the scanner keeps the owning Steam root and library folder
  with each record; new modules read `appcache/appinfo.vdf`, `config/config.vdf`,
  `config/compat.vdf`, `compatibilitytools.d` and `compatdata`, resolve the effective tool and
  derive the record fields. The `Files` trait gains bounded binary streaming so a large cache is
  never loaded as one string or one vector.
- `crates/core/src/provider`: optional `details` URI action in the manifest, its validation and
  `Provider::details_uri`.
- `crates/core/src/library`: `ExecutionView` parsed from the documented fields, row and detail
  data, the `ExecutionFilter` facet and its counts, layout and saved-view serialization, and a
  details open path through the existing `LaunchKind` handling.
- `crates/app`: the open-details command path and snapshot/view types.
- `ui`: the list-row and grid-cover badges, the native-build row hint, the detail execution section
  and "Open in Steam" action, the filter facet and chip, en and pt-BR copy, mock fixtures and
  tests.
- `providers/steam.toml`: declares the `details` action.
- Docs: new `docs/steam-linux-execution.md`, plus `docs/steam-acceptance.md` and
  `docs/providers.md` cross-references.
- Windows and every non-Steam provider keep today's behavior. No network access, no new
  dependency, and nothing under the Steam folder is written.
