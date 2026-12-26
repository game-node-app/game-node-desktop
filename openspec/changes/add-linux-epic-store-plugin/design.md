# Design

## Context

The Blood Epic plugin is a provider plus launcher-action URI templates. `packages/plugin_epic`
reads the Windows launcher's `Manifests/*.item` files under the registry/`ProgramData` roots and
uses the generic provider account, catalogue and play-time paths. Its manifest currently names one
target (`windows x86_64 msvc`) and only Windows roots, so the engine does not load it on Linux
(`packages/plugin/manifest.blood`, `packages/engine/pluginstate.blood`).

The native Epic Games Launcher AppImage preview runs on Linux and starts Windows games through
Proton. Epic does not document its installed-game metadata; `docs/epic-games-store.md` records what
the spike found.

The plan was checked again on 2026-12-25 against `main` at `2e2f2784` (#48). That check changed D2, D3,
D7 and D8.

## Goals / Non-goals

**Goals**

- Deliver the same official Epic provider on Linux: account, owned catalogue, play time, Play and
  Install, with the same identity `epic` and the same package.
- Discover installed games from the native launcher with a bounded, read-only adapter.
- Fail closed when the preview layout changes, without erasing what the app knew.
- Keep Windows discovery, actions and packaging unchanged.

**Non-goals**

- Managing Proton/Wine or running games from GameNode.
- Installing the AppImage, or registering the URI handler without a confirmation (D8).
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
`~/.local/share/com.epicgames.eglv2/installations.jsonl`: a JSONL log where the last
record for one `installationId` is the state. The first line is a header (`version`, `writtenAt`,
`entries`) without an `installationId`. Each record carries `complete`, `dir`, `namespace`,
`itemId`, `artifactId`, `platform`, `launchExecutable` and `version`; a game build says
`platform: "Windows"`. The install folder also has `.egstore/<installationId>.manifest`, written at
completion, and the cache has a manifest summary. The display name and categories are not in the
install record.

The adapter accepts the header only with `version: 1`; another version is an unknown layout. A last
line without its line end can be a write in progress: it is ignored, and the lines before it count.
Any other line that is not JSON, or has neither the header nor an `installationId`, is an unknown
layout.

**Identity.** The record id is the `artifactId`, which the app shows as the key `epic:<artifactId>`.
The account catalogue uses `appName` as its id (`packages/plugin_epic/web.blood`). They must be equal,
or one game becomes two entries without play time. They are equal for Torchlight II, Prison
Architect and Into the Breach, whose id is the readable `Blobfish`.

**Name.** The install record has no name, and the library does not take one from the catalogue for an
installed game (`merge_catalog` in `packages/library/machine.blood`). Without a name in the scan, the
title would be the 32-character id. `owned` therefore keeps a map of id to name in the private storage
of the plugin, as it does for the counters, and `scan` reads it. Without an entry, before the
first sign-in for example, `scan` takes the title from the launcher's
`cache/prod/account/<account>/library-cache.json`, and then the last part of `dir`. The folder alone is a
poor name: the one of Prison Architect is `eurekaPublic`. The cache is a list of games without sign-in
data. It is optional: at most 8 MiB, and a missing or changed file is not an error. The name of its
folder is an account id and never goes into a log.

**Add-ons and engine builds.** The install record has no categories. The namespace `ue` marks an engine
build. A record with a `parentInstallationId` is an add-on of that installation and is left out, with or without an
account (seen with The Musketeer of Darkest Dungeon, which has the same `dir` as its game). An entry that the account
knows as an add-on is left out too. The category cannot decide: more than half of
the add-ons of the reference account have `games`. The field `mainGameItem` of the catalogue does, as today. The
launcher's `library-cache.json` does not have it, so a title from there does not show that an entry is a game.

The adapter keeps the existing filters: no add-ons, no incomplete records, no engine builds, a
stable `epic:<artifactId>` id and the install location. Missing launcher data is an empty successful
scan. An unknown or changed layout is an explicit provider error that preserves previous records;
the adapter never guesses installations from arbitrary folders. It reads at most 8 MiB and 10 000
records from `installations.jsonl`, with paths up to 4 096 bytes, and never reads `auth/`,
`localstorage/`, cookies, tokens or other private WebView state. The full record is documented in
[`docs/epic-games-store.md`](../../../docs/epic-games-store.md).

### D3. Play and Install stay a URI handoff

Both actions keep the existing `com.epicgames.launcher://...` templates. The host opens the
registered desktop handler; the launcher owns Proton execution. GameNode must not spawn the AppImage,
a Wine/Proton command or an arbitrary executable, because that would bypass the reviewed launch
boundary.

The app cannot tell a missing handler on Linux today. `gnos_open` (`packages/os/shim/linux/core.c`)
answers `NO_HANDLER` only for exit code 127, which means that `xdg-open` itself could not run. Without a
handler, `xdg-open` gives another code, or tries a browser, so the user sees a general error or
nothing. Before it opens the address of a store on Linux, the worker therefore asks `xdg-mime query
default x-scheme-handler/<scheme>`:

- an empty answer is `LaunchError.NoHandler`, and nothing is opened;
- when `xdg-mime` cannot run, the address is opened as before, because nobody can tell.

This is for every store and has no store name in it. The reference AppImage was **not** registered as
the handler, and its desktop shortcut calls the AppImage directly.

The manifest opens `apps/{id}`, and the shortcut of the Linux launcher uses
`apps/<namespace>:<itemId>:<artifactId>`. The Linux launcher accepts the short form for `action=launch`
(checked on 2026-12-25 with the launcher open, in the tray and closed) and for `action=install`, which opens the
launcher's window to confirm. So the templates stay as they are.

**Opening must not wait for the launcher.** `gnos_open` waits until `xdg-open` ends. On KDE and GNOME that is at
once. On a desktop without an opener of its own, such as many window managers, `xdg-open` starts the program of the
handler itself and ends only together with it. With the launcher closed, the new process **is** the launcher. The
worker would then wait for hours, Play would get no answer, and the launcher would belong to the session of
GameNode. This comes from the script `xdg-open` and from the run in a terminal; it was not seen in GameNode, because
the reference machine has KDE.

`gnos_open` therefore starts `xdg-open` in a session of its own and waits at most five seconds. An exit code within
this time decides as today; after it the address counts as handed over, and nothing is stopped. This is for every
store and every address.

*Rejected:* never waiting. The app would lose the errors that `xdg-open` gives at once.

### D4. Reuse account, catalogue and play time

The Linux build reuses the generic WebView sign-in (`gamenode-login` uses WebKitGTK on Linux), the
per-provider secret slot, refresh rotation, owned-library sync, namespace matching and the
`epicgames` counter. No new provider method or permission is required. The manifest's
`native_access` list stays `files`, `network`, `registry`: the Windows registry entry is a Windows
disclosure and is inert on Linux, and adding a per-platform list is not needed for this feature.

**The counter can be too short.** The Linux launcher counts only the first program that it starts. For a game with a
launcher of its publisher, such as Prison Architect, it sent six seconds for each start (see
`docs/epic-games-store.md`). With an Epic account and the preference Store, GameNode shows and sends the total of
Epic, so the time of such a game is too small. The sessions that GameNode measured are right, stay on the PC, and are
shown with the preference Internal.

This change keeps the counter, as for every store with one, and documents the limit. *Rejected here:* taking the larger
of both values. The two histories have different starts and devices, and the rule would touch every store. If it is
wanted, it needs a change of its own.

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

### D7. Recognise a running game by its Proton prefix

The host looks at a process when the file name of `/proc/<pid>/exe` is in `programs`, or its path
contains one of `paths` (`rule_wants` in `packages/os/shim/linux/desktop.c`). An `argument` counts only
when `argument_marker` is an argument of the **same** process. The first plan, with the program
`proton`, the marker `waitforexitandrun` and the argument `-epicapp=`, would find nothing:

- the wrapper is a Python script, so its `exe` is the Python of the system, not `proton`;
- the Wine processes are below `/compat/runtime/`, but `waitforexitandrun` is not in their command line.

The rule is instead:

| Field | Value |
|---|---|
| `paths` | `/com.epicgames.eglv2/compat/runtime/` |
| `path_variables` | `STEAM_COMPAT_DATA_PATH` |
| `digits` | `0` |
| `priority` | `10` |

The last folder of `STEAM_COMPAT_DATA_PATH` is the `artifactId`. The path keeps the Proton of Steam and
of other launchers out. The priority is the one of Heroic and Lutris: Proton can put a Steam number in
the same processes, and it can be the real number of the Steam copy of the game.

With `process_rules`, the app knows a game only by this id. It does not read the `cwd` of a process, and
the install folder is not a second way, so there is no fallback. The launcher also names `Linux` as a
build platform. A native Linux build would not run below `compat/runtime` and would not be found. None
was observed; when one appears, `installations.jsonl` says it in `platform`, and this rule needs an
addition.

A run with Prison Architect on 2026-12-25 confirmed the rule: every Wine process had the variable with
the right id, and none had a Steam number. The Wine processes were not children of the wrapper, so the
id must come from each process and not from its parent. The processes ended within one second of the
game.

The session starts with the first Wine process, some seconds after the Python wrapper. A launcher of the
publisher, such as the one of Paradox, runs in the same Proton, so its time counts too. Epic's counter
gives the stored total, not a live session.

### D8. Detect and repair the handler from the running AppImage

A provider that is distributed as an AppImage MAY declare a Linux launcher in its manifest:
`linux_appimage { scheme, process, name, icon }`. This keeps the store name out of the core.
For Epic the values are `com.epicgames.launcher`, `EpicGamesLauncher`, `Epic Games Launcher` and
`EpicGamesLauncher`.

The host detects the running AppImage only from the process table: a process whose executable base
name contains `process` and ends in `.appimage`, without regard to case, with the exact path taken from
`/proc/<pid>/exe`. The launcher itself runs from the temporary mount `/tmp/.mount_*`, whose path must
never be registered. A second process keeps the path of the AppImage file (checked on 2026-12-25). Without such a process there is no offer, only the guidance.
It does not accept a path from the plugin, a folder scan or a user guess.

The check of D3 answers whether a handler exists. A handler
whose desktop `Exec` does not name the detected AppImage is treated as not correctly installed.
When a Play or Install request finds this, the app shows the detected path and offers to configure
the handler. Only after confirmation does it write
`~/.local/share/applications/gamenode-<provider>.desktop` with
`Exec="<appimage>" %u` and `MimeType=x-scheme-handler/<scheme>;`, register it with
`xdg-mime default`, and retry the launch. It never spawns the AppImage or Proton itself. A cancel
changes nothing.

The existing `claim_scheme` in `packages/os/setup.blood` already performs the equivalent
`xdg-mime` registration for GameNode's own sign-in scheme; the new handler reuses that shape with a
different desktop file and display name. It ignores its errors, and it always writes below
`~/.local/share`; the new code must report a failure and respect `XDG_DATA_HOME`.

## Risks / Trade-offs

- **Preview layout is undocumented and may move** → spike first, version-tolerant roots, fail
  closed with previous records kept.
- **A handler that is a script or an integration tool** → its `Exec` does not name the AppImage, and the
  app offers a repair that the user does not need. The user must be able to open the address anyway.
- **The same game in Heroic and in the native launcher** → two entries, as for Heroic and Lutris today.
- **AppImage not integrated** → explicit error and documentation; no auto-spawn.
- **No installed Epic game during development** → fixture manifests plus a packaged Linux
  acceptance with one user-installed game.
- **Antivirus/anti-cheat or launcher policy** → the launcher owns launch and Proton; GameNode only
  hands off the reviewed URI.
- **Shared `native_access` list** → `registry` remains a harmless Windows disclosure on Linux;
  revisit only if per-platform declarations become necessary.

## Migration Plan

1. Spike the native launcher data (done), then close the open questions of tasks 1.3 to 1.5.
2. Add the Linux target and roots, then the adapter and fixtures.
3. Reuse the account/catalogue/play-time flow and test it on Linux.
4. Add handler-present/handler-missing action tests and packaging coverage.
5. Run a packaged Linux acceptance with the AppImage integrated and one installed Epic game.
6. Rollback: remove the Linux target and roots; Windows behaviour and saved Epic data remain.
