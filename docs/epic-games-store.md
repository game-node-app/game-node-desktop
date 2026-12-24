# Epic Games Store

The official Epic plugin (`packages/plugin_epic`) is a provider: it discovers installed games, signs
in to the Epic account, syncs the owned catalogue and reads Epic play time. On Windows it reads the
launcher's `Manifests/*.item` files. The native Linux launcher stores its games differently, as
recorded below.

## Reference environment

Observed on 2026-12-24 on Arch Linux rolling, with the native Epic Games Launcher AppImage
`0.139.0+g4a988bb` and Torchlight II installed:

| Item | Value |
|---|---|
| Launcher | `/home/rich/Downloads/EpicGamesLauncher-x86_64.appimage` |
| AppImage mount | `/tmp/.mount_EpicGaLbBbkj` (read-only, temporary) |
| Launcher data | `~/.local/share/com.epicgames.eglv2` |
| Launcher cache | `~/.cache/com.epicgames.eglv2` |
| Game | Torchlight II |
| Install folder | `/data/DADOS_LINUX/geral/epic/Torchlight2` |
| Build | `1.27.0.0-Windows-55809_202612111523` |

The launcher is a native program (`eglv2`, Rust with a WebView), not the Windows launcher under
Wine. Installed games are Windows builds and run through a Proton runtime that the launcher owns.

## Files that describe an installation

### `installations.jsonl`

`~/.local/share/com.epicgames.eglv2/installations.jsonl` is the current source for installed games.
It is an append-only JSONL log; the **last record for one `installationId` is its state**. A missing
file or launcher is an empty successful scan. The fields of one installation record:

| Field | Meaning |
|---|---|
| `installationId` | The launcher's id for this installation, also the `.egstore` manifest name |
| `complete` | `true` only after the download and assembly finished |
| `dir` | Absolute install folder |
| `namespace`, `itemId`, `artifactId` | The three Epic ids; `artifactId` is the Windows app name |
| `platform` | `Windows` for a game build, even on Linux |
| `launchExecutable` | The program inside the folder, for example `Torchlight2.exe` |
| `version`, `tags`, `sidecar` | Build version and launcher bookkeeping |
| `writtenAt` | When this record was appended |

Torchlight II had `installationId C9AFF4858403C9AD0862A1C1279080DC`, namespace
`8432511ef63b489b843d21ff486a0355`, item `6e797b10bc2d4bbb808d14655a30afa1`, artifact
`8e425d507bd6473dbb927f0fea8ef4f6`, `complete: true` and `launchExecutable: Torchlight2.exe`.

### The install folder

Inside the install folder, `.egstore/<installationId>.manifest` is the binary build manifest (about
177 KB for Torchlight II). It is written when the install completes. `.egstore` is launcher-owned;
the plugin only needs its presence to confirm that the folder belongs to the installation, and it
does not need to parse the binary manifest to discover games.

### Manifest summary

`~/.local/share/com.epicgames.eglv2/cache/manifest-summaries/<installationId>.json` is a compact
summary of the manifest: `formatVersion` (3), `buildVersion`, `manifestBytes`, `manifestSha1`,
`fileCount`, `installSize` and `downloadSize`. It does not name the app or its folder, so it is not
a discovery source by itself.

### Display name and catalogue facts

The installation record has no display name or categories. They come from the account catalogue at
`~/.local/share/com.epicgames.eglv2/cache/prod/account/<account>/library-cache.json` (and the public
catalogue cache). For Torchlight II that file gives `title: "Torchlight II"`, the same `appId` triple
and the genre/feature tags. The plugin should keep using the Epic API for names and matching and use
the local cache only as the reference used while checking a scan.

`settings/app-settings.json` holds the default install folder (`/home/rich/Games` in the reference
run) and launcher preferences. It is **not** the list of installed games; the reference game was on
another volume. `settings/game-settings.json` was empty (`games: {}`) despite the installed game.

## Proton and the game prefix

The launcher manages its own Proton under:

```text
~/.local/share/com.epicgames.eglv2/compat/runtime/<runtime>/
~/.local/share/com.epicgames.eglv2/compat/compatdata/<artifactId>/pfx/
```

In the reference run the runtime was `GE-Proton11-14` (about 1.6 GB, from the GloriousEggroll
release of 598 620 532 bytes). `compat/runtime/pin-cache.json` still named `GE-Proton10-34`, while
the launcher's built-in pin kept `GE-Proton11-14`. The Torchlight II prefix was
`compat/compatdata/8e425d507bd6473dbb927f0fea8ef4f6/pfx` (about 300 MB), its `version` file said
`11.0-100`, and `config_info` pointed at the `GE-Proton11-14` runtime and its `default_pfx`.

The prefix exists only after the first launch. Before it, the launcher logs
`Proton prefix not built yet`. This Proton is separate from Steam's and from the system; the Epic
plugin and GameNode must not manage or edit it. The launcher runs the game, and GameNode only hands
over the launch URI.

## Launch and Install on Linux

The desktop shortcut uses the reviewed URI directly:

```text
com.epicgames.launcher://apps/<namespace>:<itemId>:<artifactId>?action=launch
```

On the reference machine `xdg-mime query default x-scheme-handler/com.epicgames.launcher` returned
empty: the AppImage is not registered as the desktop handler, and the shortcut works because its
`Exec` calls the AppImage with that URI. A Play or Install request through the URI handler therefore
fails unless the user integrates the AppImage (AppImageLauncher or a manual desktop entry). The
plugin must not spawn the AppImage, Wine/Proton or an arbitrary executable to work around it.

## Difference from the Windows adapter

| | Windows | Linux (native launcher) |
|---|---|---|
| Installed games | `Manifests/*.item` JSON under the registry/`ProgramData` root | `installations.jsonl`, last record per `installationId` |
| Complete flag | `bIsIncompleteInstall` | `complete` |
| App id | `app_name` | `artifactId` |
| Name | `display_name` in the item | account `library-cache.json` |
| Categories | `app_categories` in the item | account catalogue tags |
| Launch | `com.epicgames.launcher://...` | same URI, but no handler registered by the plain AppImage |
| Proton | Windows launcher/Proton tool | launcher-owned `compat/runtime/<runtime>` and `compat/compatdata/<artifactId>/pfx` |

The Linux scan must therefore use a different adapter, not only different roots: the record shape
and the identity source change. A game build carries `platform: "Windows"` on Linux.

## Discovery rules for the Linux adapter

- Read the last record per `installationId`; accept only `complete == true` and an existing `dir`.
- Keep `epic:<artifactId>` as the stable id and project `namespace` and `itemId` as catalogue fields.
- Take the display name and categories from the Epic catalogue, not from the install record.
- Missing launcher or `installations.jsonl` is an empty successful scan; an unreadable or unknown
  layout fails only the Epic provider and preserves its previous records; never guess a game from an
  arbitrary folder.
- Do not read `auth/`, `localstorage/`, cookies, tokens or other private WebView state.
- Bounds: at most 8 MiB and 10 000 records from `installations.jsonl`, and at most 4 096 bytes for a
  path. These limits are proposed, not measured.

## Not verified

A launch through Proton was not observed: the one-time setup was still downloading
`GE-Proton11-14`, so the game process tree, the exact Proton command and play time after a session
remain unverified. The URI handler is also absent on the reference machine.
