# Design

## Context

The Blood Epic plugin is a provider plus launcher-action URI templates. `packages/plugin_epic`
reads the Windows launcher's `Manifests/*.item` files under the registry/`ProgramData` roots and
uses the generic provider account, catalogue and play-time paths. Its manifest currently names one
target (`windows x86_64 msvc`) and only Windows roots, so the engine does not load it on Linux
(`packages/plugin/manifest.blood`, `packages/engine/pluginstate.blood`).

The native Epic Games Launcher AppImage preview runs on Linux and starts Windows games through
Proton. Its installed-game metadata and WebView state are not documented. The old proposal recorded
the WebView state under `~/.local/share/com.epicgames.eglv2`, but that is not, by itself, a game
install manifest.

## Goals / Non-goals

**Goals**

- Deliver the same official Epic provider on Linux: account, owned catalogue, play time, Play and
  Install, with the same identity `epic` and the same package.
- Discover installed games from the native launcher with a bounded, read-only adapter.
- Fail closed when the preview layout changes, without erasing what the app knew.
- Keep Windows discovery, actions and packaging unchanged.

**Non-goals**

- Managing Proton/Wine or running games from GameNode.
- Installing or integrating the AppImage, or registering the URI handler automatically.
- Reading the launcher's cookies, tokens or private WebView storage.
- Changing or testing the Windows adapter, its package layout or Windows acceptance.
- macOS or a new provider identity.

## Decisions

### D1. One provider, platform-specific roots and targets

Keep plugin id `org.gamenode.plugin.epic`, provider id `epic` and the `epicgames` play-time source.
Add a `linux x86_64 gnu` target and `provider.roots.linux`; keep the Windows registry and
`ProgramData` roots unchanged. The host already selects the target and roots for the running system
(`packages/engine/pluginstate.blood`, `packages/plugin/manifest.blood`), so no store-specific branch
is added to the engine.

### D2. Discover from the launcher's install records, not from private WebView state

The spike of 2026-12-23 (local time, UTC-3; Arch Linux, launcher `0.139.0+g4a988bb`, Torchlight II) found that the
native launcher does not write the Windows `Manifests/*.item` files. Its current source is
`~/.local/share/com.epicgames.eglv2/installations.jsonl`: an append-only JSONL log where the last
record for one `installationId` is the state. Each record carries `complete`, `dir`, `namespace`,
`itemId`, `artifactId`, `platform`, `launchExecutable` and `version`; a game build says
`platform: "Windows"`. The install folder also has `.egstore/<installationId>.manifest`, written at
completion, and the cache has a manifest summary. The display name and categories are not in the
install record; they come from the account catalogue
(`cache/prod/account/<account>/library-cache.json`).

The adapter keeps the existing filters: no add-ons, no incomplete records, no engine builds, a
stable `epic:<artifactId>` id and the install location. Missing launcher data is an empty successful
scan. An unknown or changed layout is an explicit provider error that preserves previous records;
the adapter never guesses installations from arbitrary folders. It reads at most 8 MiB and 10 000
records from `installations.jsonl`, with paths up to 4 096 bytes, and never reads `auth/`,
`localstorage/`, cookies, tokens or other private WebView state. The full record is documented in
[`docs/epic-games-store.md`](../../../docs/epic-games-store.md).

### D3. Play and Install stay a URI handoff

Both actions keep the existing `com.epicgames.launcher://...` templates. The host opens the
registered desktop handler; the launcher owns Proton execution. If the scheme has no handler, the
existing handler-missing path shows an actionable error and starts no process. GameNode must not
spawn the AppImage, a Wine/Proton command or an arbitrary executable, because that would bypass the
reviewed launch boundary. The reference AppImage was **not** registered as the handler
(`xdg-mime` returned empty); its desktop shortcut calls the AppImage directly. The acceptance run
therefore needs the AppImage integrated first, or a separate decision to add a reviewed fallback.

### D4. Reuse account, catalogue and play time

The Linux build reuses the generic WebView sign-in (`gamenode-login` uses WebKitGTK on Linux), the
per-provider secret slot, refresh rotation, owned-library sync, namespace matching and the
`epicgames` counter. No new provider method or permission is required. The manifest's
`native_access` list stays `files`, `network`, `registry`: the Windows registry entry is a Windows
disclosure and is inert on Linux, and adding a per-platform list is not needed for this feature.

### D5. Windows stays untouched and out of scope

The Windows target, roots, discovery adapter, actions, tests and acceptance remain as they are and
are **not** part of this change. The Linux work must not edit Windows code or tests. Windows
acceptance is not required to finish this change; only the Linux paths are built, tested and
accepted here. Platform-specific code is split by branch inside the plugin, not by a second
provider identity.

### D6. Packaging follows the target

`packages/devtool/stage.blood` already builds every `packages/plugin_*` whose manifest names a
target for the system. Adding the Linux target and entrypoint is enough to ship the plugin on
Linux; a packaging test asserts the executable and manifest are present.

### D7. Recognise a running game through the Proton wrapper

The observed tree has `proton waitforexitandrun <game>.exe -epicapp=<artifactId>` at the top, and
`wineserver`, `winedevice.exe`, `xalia.exe` and the game under it. The game process `exe` is
`wine-preloader`, not the game executable, and its `cwd` is the install folder. The manifest's
existing `process_rules` can express this: `programs` names the wrappers, `paths` contains
`/compat/runtime/`, `argument_marker` is `waitforexitandrun`, and `argument` is `-epicapp=`.
`digits: 0` accepts the 32-character hexadecimal id because the reader then allows ASCII letters;
the marker and prefix keep the match narrow. A future explicit hexadecimal id field is optional and
not required here.

The parent chain attributes the wine and game processes to the wrapper that carries the id. The
engine starts the session at the earliest process start and computes elapsed time from the process
clock; Epic's counter API supplies the stored total, not a live session. A process with no matching
id and no `cwd` inside an installed folder is not guessed.

### D8. Detect and repair the handler from the running AppImage

A provider that is distributed as an AppImage MAY declare a Linux launcher in its manifest:
`linux_appimage { scheme, process, name, icon }`. This keeps the store name out of the core.
For Epic the values are `com.epicgames.launcher`, `EpicGamesLauncher`, `Epic Games Launcher` and
`EpicGamesLauncher`.

The host detects the running AppImage only from the process table: a process whose executable base
name contains `process` and ends in `.appimage`, with the exact path taken from `/proc/<pid>/exe`.
It does not accept a path from the plugin, a folder scan or a user guess.

`xdg-mime query default x-scheme-handler/<scheme>` answers whether a handler exists. A handler
whose desktop `Exec` does not name the detected AppImage is treated as not correctly installed.
When a Play or Install request finds this, the app shows the detected path and offers to configure
the handler. Only after confirmation does it write
`~/.local/share/applications/gamenode-<provider>.desktop` with
`Exec="<appimage>" %u` and `MimeType=x-scheme-handler/<scheme>;`, register it with
`xdg-mime default`, and retry the launch. It never spawns the AppImage or Proton itself. A cancel
changes nothing.

The existing `claim_scheme` in `packages/os/setup.blood` already performs the equivalent
`xdg-mime` registration for GameNode's own sign-in scheme; the new handler reuses that shape with a
different desktop file and display name.

## Risks / Trade-offs

- **Preview layout is undocumented and may move** → spike first, version-tolerant roots, fail
  closed with previous records kept.
- **AppImage not integrated** → explicit error and documentation; no auto-spawn.
- **No installed Epic game during development** → fixture manifests plus a packaged Linux
  acceptance with one user-installed game.
- **Antivirus/anti-cheat or launcher policy** → the launcher owns launch and Proton; GameNode only
  hands off the reviewed URI.
- **Shared `native_access` list** → `registry` remains a harmless Windows disclosure on Linux;
  revisit only if per-platform declarations become necessary.

## Migration Plan

1. Spike the native launcher data and record paths, schema and version.
2. Add the Linux target and roots, then the adapter and fixtures.
3. Reuse the account/catalogue/play-time flow and test it on Linux.
4. Add handler-present/handler-missing action tests and packaging coverage.
5. Run a packaged Linux acceptance with the AppImage integrated and one installed Epic game.
6. Rollback: remove the Linux target and roots; Windows behaviour and saved Epic data remain.
