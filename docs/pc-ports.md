# PC ports

**PC ports** installs community native PC ports and decompilation projects that run on
Windows, and native Linux builds on Linux. The catalog is browsable on signed-in Windows and
Linux builds. GameNode downloads the
port project's own release, asks for the game files the port needs, places or extracts
them as the recipe says, and registers the result as an ordinary DRM-free library entry.
GameNode never supplies game content, keys or firmware.

Native Linux installs are in progress and have known gaps; see [Linux scope](#linux-scope).

## Work queue

Set on 2026-11-29, after PR #31. Each item starts from an up-to-date `main` once the item
before it is merged.

1. **Catalog scroll performance:** #22 (the catalog stutters while scrolling).
2. **Port pipeline safety and integrity:** #23 (a failed or cancelled install can delete a
   non-empty target folder), #24 (an unverified upstream release installs without
   confirmation), #25 (Linux rejects non-`.exe` executables and git-archive tarballs) and
   #26 (archive extraction, permissions and downloads).
3. **OpenSpec change `add-linux-port-install-options`.**
4. **OpenSpec change `add-plugin-file-delivery`.** Starts after items 1–3 are complete and
   merged. Its copy-search rule depends on item 3.

## Catalog source and credit

The catalog is read from the public Quiver Catalog API at
`https://api.quiverlauncher.com/api/v1`. The client lives in
`crates/platform/src/ports/quiver.rs` and is built from the public OpenAPI description,
not from Quiver's code. It uses unauthenticated, read-only requests only:

- `/apps` is paged at `limit=100` with `nextCursor`, up to 200 pages.
- `/apps/{slug}` and `/apps/{slug}/releases` are read for a detail pane and, together
  with the entry's withdrawn releases, when an install starts.

Every request carries
`User-Agent: GameNode-Desktop/<version> (+https://github.com/game-node-app/game-node-desktop)`.
No authorization header, cookie, account id, device id or GameNode token is sent.
HTTP 429 is retried after `Retry-After` when that is at most 60 seconds; a longer
cool-down is reported as rate limiting instead of stalling the worker. Without
`Retry-After`, the client backs off exponentially, and a request is attempted at most
four times. No POST, report, review or other write endpoint is ever called.

Upstream responses are mapped into GameNode's own catalog model. Unknown fields are
ignored. Pages are parsed item by item; an item missing `catalogId`, `slug` or `name` is
skipped and counted. More than 20 % skipped (exactly 20 % is accepted), an empty listing,
or a listing that ends before its last page fails the whole refresh, so a breaking
upstream change is reported instead of half-applied.

PC ports shows the text **Port catalog by quiverlauncher.com** in the catalog view and in
the detail pane. It is a link that opens `https://quiverlauncher.com` in the system
browser; it is translated, while entry names, descriptions and recipe labels are shown as
received. There is no Quiver logo or icon, and nothing suggests that Quiver endorses
GameNode. Quiver's packages are "All rights reserved", and its trademark policy allows
truthful text references but not its logo. Each entry also credits its port project and
author as the upstream names them.

### One card per game

The catalog can list several independent ports for the same original game (OpenTyrian2000 and
OpenTyrian2000 Engaged, the several Bloodborne projects, and so on). By default the grid and list
show one card per game, with a **2 ports** style badge, so the catalog does not look like it has
duplicate rows. The detail pane lists every port for that game and switches between them without
closing; the **Group by game** toolbar toggle turns the grouping off and shows each port as its own
card. Grouping is a view concern only: every entry is still listed and searchable, and the chosen
variant is what Install opens.

### Accepted API risk

The product owner accepts that the upstream API may change shape, add authentication or
block GameNode. There is no agreement with Quiver and no support channel; GameNode only
reads the public endpoints it documents. If the API stops working, catalog refreshes fail;
the local cache and the GameNode overlay keep working, and installed ports never depend on
the API. We do not mirror or re-host the catalog, its artwork, its releases or its game
data.

### Cache, refresh and offline behaviour

- The last complete listing is stored in the `port_catalog_snapshot` table and shown
  immediately on later visits. See [local-state.md](local-state.md) for the stored fields.
- The first fetch runs when PC ports is first opened. A snapshot older than 24 hours is
  refreshed in the background, at most once a day and at most one attempt per day while
  refreshes keep failing. **Refresh** starts one on demand and is coalesced into a refresh
  that is already running.
- A new snapshot replaces the stored one only after the source returned a complete,
  validated listing. A failed refresh keeps the previous snapshot and reports the stale
  state; with no usable snapshot, PC ports shows the unavailable state with **Retry**.
- The catalog status is `idle`, `refreshing`, `ready`, `stale` or `unavailable`, and the
  header shows when the cached copy was last updated.
- Entry details and releases are not part of the listing. They are fetched when the detail
  pane needs them or an install starts, and reused in memory for 15 minutes. Installing a
  port whose release list cannot be loaded does not start and reports that the release
  information is unavailable.
- An installed port is an ordinary DRM-free entry. It launches, tracks playtime and backs
  up saves offline with no catalog present.

## The GameNode overlay

`ports/overlay.toml` in this repository corrects and extends the upstream catalog, keyed by
the upstream's stable `catalogId`. The copy in the repository is embedded into the
application at build time with `include_str!`, so PC ports always has a valid overlay,
including on the first run and offline. The host may fetch a newer copy from
`https://raw.githubusercontent.com/game-node-app/game-node-desktop/main/ports/overlay.toml`
with an ETag. The fetch runs when PC ports is opened and on **Refresh**, one request at a
time, with redirects disabled, a 60-second timeout and a 1 MiB document cap.

A copy that fails to parse or validate, or that declares a newer major `schema_version`,
is ignored whole. The newest valid copy already stored (or the bundled copy) stays in use,
and an accepted overlay is re-merged into the cached catalog without another fetch. A
failed copy therefore leaves the previous overlay in full effect.

### Merge rules

- An overlay scalar field replaces the upstream value when present; an omitted field keeps
  the upstream value.
- An overlay `setup_file` list replaces the whole upstream `setupFiles` list, because
  partial merging of recipe slots is too easy to get wrong. `setup_file = []` removes
  guided setup.
- `hidden = true` removes the entry from the list. An existing installation stays in the
  library and keeps its provenance.
- `launcher` becomes the DRM-free registration's executable and launcher; `gameplay`
  becomes its gameplay executables.
- Only entries that support Windows are listed, including entries without a recipe.
- The overlay cannot introduce an entry the upstream does not list, and it cannot change
  the recipe's `folderName`, `filesToAdd`, `releaseAssetFilter`, `preferredExecutables`,
  description, artwork or supported operating systems. Those come from the upstream.
- Extractor pins are derived from the package slots of the current overlay. A re-merge
  never keeps a pin the overlay no longer declares.

Unknown fields are ignored by the parser, so a misspelt field silently does nothing. Only
the errors listed under [Validation](#validation) reject an overlay.

### Schema

Top level:

| Field | Required | Meaning |
| --- | --- | --- |
| `schema_version` | yes | Major version. This build accepts `1`; missing (`0`) or newer versions are rejected whole. |
| `extractor` | no | `[[extractor]]` tables for the tools that package slots use. |
| `entry` | no | Entries keyed by the upstream `catalogId` (`[entry."qcat_..."]`). |

`[[extractor]]` pins one extraction tool:

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | yes | Unique id referenced by `from_package.extractor`. |
| `name` | yes | Name shown in the interface. |
| `repository` | yes | `owner/repo` on GitHub; a `https://github.com/` prefix is also accepted. |
| `tag` | yes | The release tag, such as `v1.2.3`. |
| `asset` | yes | The release asset file name. |
| `sha256` | yes | 64 hexadecimal characters for the asset. Lowercase by convention. |
| `license` | yes | The tool's licence, shown with the helper tools. The loader does not reject an empty value, but author it. |
| `executable` | yes | The executable inside the extracted tool folder, as a safe relative path. |
| `args` | yes | Argument template. It may be empty in the schema; in practice it must point the tool at `{out}` and at the packages, or output validation fails. |

`[entry."<catalogId>"]` corrects one upstream entry:

| Field | Required | Meaning |
| --- | --- | --- |
| `gamenode_game_id` | no | GameNode game id used as matching evidence. `0` is the "not authored yet" placeholder and is treated as absent. |
| `launcher` | no | Launch executable relative to the install folder. It becomes both the executable and the launcher. A scalar is Windows; `{ windows = "...", linux = "..." }` names each platform. |
| `gameplay` | no | Gameplay executables relative to the install folder. `[]` clears the upstream list. A scalar list is Windows; `{ windows = [...], linux = [...] }` names each platform. |
| `license` | no | The port project's licence. The upstream listing has no licence field. |
| `release` | no | A release version to install instead of the upstream verified one. It must match a release `version` exactly. |
| `edition` | no | A note about the entry carried on the merged entry and shown in the detail pane as a warning, such as what the player must supply from their own copy. The README-derived notes are listed in [`linux-port-edition-notes.md`](linux-port-edition-notes.md). |
| `linux_reviewed` | no | An advisory record that a guided recipe was looked at for Linux. It is not a gate: any required recipe whose slots accept a direct file or folder installs. Defaults to `false`. |
| `hidden` | no | `true` removes the entry from the list. Defaults to `false`. |
| `setup_file` | no | Replaces the upstream setup-file list. |

`[[entry."<catalogId>".setup_file]]` describes one file or folder the player supplies:

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | yes | Unique within the entry. |
| `label` | no | Name shown in the interface; defaults to the id. |
| `prompt` | no | Extra instruction shown with the slot. |
| `kind` | no | `file` or `folder`. Defaults to `folder` when `contains` or `from_package` is present, else `file`. |
| `required` | no | Defaults to `true`. An optional slot can be skipped. |
| `destination` | no | Relative path under `root` where an accepted choice is copied. |
| `root` | no | `app` (the port's folder), `data` (Windows `%APPDATA%`, Linux `$XDG_DATA_HOME`), `config` (Windows `%APPDATA%`, Linux `$XDG_CONFIG_HOME`) or `localData` (Windows `%LOCALAPPDATA%`, Linux `$XDG_DATA_HOME`). Defaults to `app`; only applies with `destination`. |
| `flag` | no | Pass the choice's path to the port after this flag. A flag ending in `=` joins the path (`--iso=<path>`). |
| `positional` | no | Pass the choice's path as an argument of its own, before flags. Defaults to `false`. |
| `env` | no | Environment variable the launch receives with the choice's path. |
| `contains` | no | Files a folder must contain, such as `eboot.bin` or `sce_sys/param.sfo`. Markers must name files. |
| `extensions` | no | File-picker suffixes, without a dot. |
| `accepted` | no | Any one of these hashes accepts the choice: a table with `algo` (`sha256` or `sha1`), `value` (hex) and `label` (the dump's name). |
| `hash_file` | no | Folder file the accepted hashes apply to. Defaults to the first `contains` entry. |
| `from_package` | no | `{ extractor = "<id>", title_id = "...", needs_update = "..." }` lets console packages produce the folder. |
| `packages_only` | no | `true` means the slot has no direct input path and needs the console-package extractor. Linux blocks the entry with the console-extraction reason. Defaults to `false`. |

A slot uses exactly one of `destination`, `flag`, `positional` and `env`. With none of
them the port asks for the choice itself; GameNode only validates it and passes nothing.
The user's original file or folder is never moved or modified.

`from_package.extractor` is required. `title_id` and `needs_update` are shown to the user.
The install plan requires an update package when `needs_update` is set; GameNode does not
read package metadata to check the title or version. The slot's `contains` markers and
accepted hashes decide whether the extracted folder is the right dump.

### Validation

An overlay is rejected whole when:

- the document is not valid TOML;
- `schema_version` is missing or newer than the build supports;
- an extractor id is declared twice, or an extractor is missing a required field, has a
  SHA-256 that is not 64 hexadecimal characters, or has an executable that is not a safe
  relative path;
- an entry has an empty catalog id, or a `launcher` or `gameplay` path that is not a safe
  relative path;
- a setup slot has no id, more than one placement, an unsafe `destination`, `contains` or
  `hash_file` path, an invalid environment variable name, an accepted hash of the wrong
  length or with non-hex characters, `from_package` on a `file` slot, an empty or
  undeclared `from_package.extractor`, or a duplicate slot id.

A safe relative path uses `/` or `\`, is not absolute and has no drive prefix, `.` or `..`
component, control character or empty component. Unsafe paths are refused before anything
is written.

Two things are checked later instead of at parse time:

- An `args` template is expanded before the tool runs. `{package}`, `{update}` and `{out}`
  must each be an argument of their own; any other braces reject the template.
  `{update}` needs an update package.
- A folder slot with accepted hashes and neither `hash_file` nor `contains` parses, but no
  choice can be accepted because there is no file to hash.

An overlay entry whose catalog id matches no upstream entry is valid and unused.

### Example

The block below is an example, not real catalog data. The catalog id, game, tool, digests
and title id are fictional. It shows an entry with the scalar corrections, a required
game-folder slot, an accepted hash and a package option.

<!-- overlay-example -->

```toml
# Example only: this entry, tool and every digest below are fictional.
schema_version = 1

[[extractor]]
id = "example-pkg-tool"
name = "Example PKG extractor"
repository = "example-owner/example-pkg-tool"
tag = "v1.0.0"
asset = "example-pkg-tool-win64.zip"
sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
license = "MIT"
executable = "example-pkg-tool.exe"
# This fictional tool merges the update itself; a tool without {update} is run twice by GameNode.
args = ["extract", "{package}", "--update", "{update}", "--out", "{out}"]

[entry."qcat_example_port"]
gamenode_game_id = 0
launcher = "Example Game Launcher.exe"
gameplay = ["Example Game.exe"]
license = "GPL-3.0-or-later"
release = "v1.2.3"
edition = "Example edition note."

[[entry."qcat_example_port".setup_file]]
id = "game"
label = "Example Game (EXAMPLE0000) with update 01.00"
kind = "folder"
required = true
contains = ["eboot.bin", "sce_sys/param.sfo"]
hash_file = "eboot.bin"
accepted = [
  { algo = "sha256", value = "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789", label = "EXAMPLE0000 01.00" },
]
destination = "EXAMPLE0000"
from_package = { extractor = "example-pkg-tool", title_id = "EXAMPLE0000", needs_update = "01.00" }
```

The example is a test fixture. The test `the_documented_overlay_example_parses_and_validates`
in `crates/core/src/ports/overlay.rs` reads this file with `include_str!`, extracts the
first TOML block after the `<!-- overlay-example -->` marker, and parses and validates it
through the real overlay loader. Run it with:

```sh
cargo test --locked -p gamenode-core the_documented_overlay_example_parses_and_validates
```

### Lantern Engine: how it finds the game folder

These findings come from Lantern Engine's source at `v0.9.39-beta.31`. Windows acceptance
is task 10.1.

| Finding | Value |
| --- | --- |
| Mechanism | A folder picker on the launcher's Play page, with a detected default. |
| Stored in | `game_dir` in `%APPDATA%\Lantern Engine\settings.json`. |
| Detected default | `<parent of the package folder>\CUSA03173`, used while `game_dir` is empty. |
| Package folder | `BloodbornePC` inside the install folder, because the release archive nests everything there. |
| Resulting recipe | Launch `BloodbornePC/Lantern Engine.exe` and copy the game folder to `CUSA03173` in the install folder. |

The recipe needs no `config_write` step, because the copy lands where Lantern Engine looks
first. The folder name does not limit the edition: Lantern Engine reads the title from
`sce_sys/param.sfo`.

The recipe lists no hashes. Lantern Engine's launcher accepts several retail title ids at
version 01.09, and its engine compares the game image at every start, so it decides what it
can run. GameNode only checks that the folder has `eboot.bin` and `sce_sys/param.sfo`.

### The pinned PS4 PKG extractor (task 1.2)

The overlay pins [`paulomanrique/ps4-pkg-extractor`](https://github.com/paulomanrique/ps4-pkg-extractor).
It is a small command-line tool with an open licence that runs on Windows, and GameNode
maps its decryption failures to a clear encrypted-package message.

| Finding | Value |
| --- | --- |
| Repository (`owner/repo`) | `paulomanrique/ps4-pkg-extractor` |
| Tag | `v0.0.1` |
| Asset | `pkgextract-x86_64-pc-windows-msvc.zip` |
| SHA-256 | `0c736ee02779fb5cf4403a91da23f94fdaa72debf995be0c400ac9c36acee63a` |
| Licence | Unlicense |
| Executable inside the tool folder | `pkgextract.exe`, at the archive root |
| Argument template | `["{package}", "-o", "{out}", "--overwrite"]` |

The public metadata was checked against the GitHub release on 2026-11-21: the release
`v0.0.1` (published 2026-03-06) publishes
`pkgextract-x86_64-pc-windows-msvc.zip` with the API digest
`sha256:0c736ee02779fb5cf4403a91da23f94fdaa72debf995be0c400ac9c36acee63a`, which matches
the overlay pin. The README documents the `pkgextract.exe` binary and the
`pkgextract <file.pkg>` usage; the source shows `-o/--output` and `-f/--overwrite`, so the
long `--overwrite` in the template is accepted. The Unlicense text is in the repository.

### Extractor evaluation

Public command-line extractors were compared for a Windows build, a clear licence, CLI
use, output layout and update handling. Only the selected tool is pinned; the others are
recorded so a future overlay update can revisit the choice.

| Candidate | Licence | Windows CLI | Output and update handling | Decision |
| --- | --- | --- | --- | --- |
| `paulomanrique/ps4-pkg-extractor` `v0.0.1` | Unlicense | `.zip` with `pkgextract.exe` | Writes the game tree directly under `-o <folder>`; one package per run and no merge, so GameNode merges the update (D8) | **Pinned** |
| `Antti/orbis` `v0.6.0` | Apache-2.0 | `.zip` with the `orbis` CLI | `extract` writes the game tree; `install update.pkg --base ... --merge` merges in place but needs a prior extraction and keeps a `.orbis-install` sidecar, so it is a stateful two-command flow that does not fit the single-run `{package}`/`{update}`/`{out}` template | Not pinned; candidate for a future overlay update |
| `mathisto/pkgextract` | LGPL-3.0 | Single-file `PkgTool.exe` | Writes game files under `<output>\uroot`, so the recipe would need a fixed subfolder | Not pinned |
| `murums04/ps4-pkg-extractor-ui` | GPL-3.0 | No; desktop GUI | Queues games and updates into title folders, but is not scriptable | Not pinned |

`paulomanrique/ps4-pkg-extractor` was chosen because its output lands at the slot's
output root, its single-package CLI maps directly to `{package}` and `{out}`, and its
Unlicense has no redistribution conditions for the pinned helper. Its dependency on
`orbis-pkg-util` (MIT OR Apache-2.0) skips package entries whose key it lacks and reports
decryption failures from the package or PFS layer. The runner maps output that names an
encrypted package, a decryption failure or a missing key to the encrypted-package failure
below; if the tool fails without naming encryption, the output folder fails the slot's
markers and the job reports the missing markers instead.

The tool's usage is `pkgextract <package.pkg> -o <folder>`. It takes **one package per
run** and has no update or merge option. It also refuses an output folder that already
exists unless `--overwrite` is passed; the runner pre-creates an empty output folder, so
the template must keep that flag. The maintainer's Windows check, recorded here when the
pin was authored, used a base and update package from a dump the developer owns:

- the base package produced 28,830 files (31.5 GB);
- the update package produced a partial tree of 442 files: 423 replace files in the base
  and 19 are new, such as `sce_discmap_patch.plt` and `sce_sys/changeinfo/*`;
- merging every update file over the base at the same relative path, without deleting
  anything, produced 28,849 files, and `sce_sys/param.sfo` reports version 01.09
  afterwards. Lantern Engine accepts that version and decides for itself which retail
  title ids it can run.

Because the tool merges nothing, GameNode runs it twice when a slot has an update
package: the base extracts into the slot's output folder and the update into a temporary
folder beside it, inside the staging folder and on the same volume. GameNode then moves
each update file over the base. Nothing in the base is deleted, and the base is never
copied. Validation runs on the merged folder only, because the update tree alone does not
carry the slot's markers. A tool whose template contains `{update}` is run once instead,
because it merges the update itself.

`ports/overlay.toml` declares this extractor and gives the Lantern Engine `game` slot a
`from_package` option with `needs_update = "01.09"` and no `title_id`; the folder option
still works. The loader, download, hash check, two-run extraction, merge and runner
described below are implemented and tested. The Windows acceptance of the merged folder
by Lantern Engine itself remains task 10.1.

## Guided setup and installation

### Before the job starts

**Install** opens the guided setup surface. It confirms the release, asks for the parent
folder (the last one used is offered first), shows one slot for every file or folder the
merged recipe asks for, and lets a package-capable slot switch between a user-picked
folder and a base package plus, when the recipe requires it, an update package. A slot
that has a package option opens on the package choice; **Extracted folder** is the other
position of the same control, for a game folder that is already unpacked. Required slots
block the install; optional slots can be skipped. The modal can be closed while the job
keeps running.

When the user starts, the host loads the entry detail and release list, merges the overlay
again and plans the install. Planning is pure and every failure happens before a job is
queued:

- The entry must support the running platform.
- The release is the overlay's pinned version when it names one, else the upstream
  verified version. A withdrawn release is refused with its reason, and a pinned version
  that no longer exists is refused as unavailable.
- The platform's asset is chosen by the recipe's `releaseAssetFilter`, then by operating
  system, then by architecture: x86-64 first, unknown next, anything else last. An asset
  without a declared operating system is not assumed to belong to the running platform.
  The detail pane, the setup modal and the malware confirmation use the same selection.
  Only `zip`, `7z`, `tar`/`tar.gz`/`tgz` and a bare `.exe` (or a Linux AppImage/bare
  executable) are installable; an installer-only entry is listed but Install is unavailable.
- The file needs a checksum. A file whose verified checksum changed upstream, or that a
  malware scan flagged, needs the explicit confirmations the modal asks for. With no
  checksum at all, the install cannot be planned.
- The install subfolder is named from the recipe's `folderName`, else the entry name,
  else the slug, sanitized for Windows. It must be absent or empty, must not be a
  registered game folder or sit inside one, and the volume must have room for the
  download, twice its size as an extraction estimate, the supplied files, and twice the
  size of a package slot's base and update packages as its extraction estimate. A plan
  that refuses one of these rules is reported with a translated reason, not a raw error.
- Every `filesToAdd` path must be safe, and every required slot must have a choice. A
  choice for an optional slot that disappeared between picking and starting is skipped.

The plan also fixes the launch arguments: positional paths first, then flags (a joined
flag keeps its value attached), and the user's own arguments follow them later. `env`
slots become the port's launch environment.

### Running an install

One worker thread runs every install; jobs queue behind it, because hashing and copying
large dumps in parallel only causes disk contention. The phases are:

```text
Queued -> Resolving -> Downloading -> Verifying -> Extracting
       -> SuppliedFiles(slot i: Hashing | Extracting package | Copying)
       -> Finalizing -> Registering -> Completed
       -> Finalizing -> AwaitingExecutable -> Registering -> Completed
  any unfinished -> Cancelling -> Cancelled
  any unfinished -> Failed(reason)
  any unfinished -> Interrupted(reason)   (startup recovery, after cleanup)
```

All work for `<parent>\<folder>` happens in `<parent>\.gamenode-staging-<job id>`, on the
target volume. Every path the job creates under the install folder, the staging folder or
an external root is journaled before it is written. Finalizing is one directory rename, so
nothing is ever half visible at the final path.

The release asset is downloaded to `<data_dir>/ports/cache/<catalogId>/<version>/` and
checked against its SHA-256 before extraction. A mismatch deletes the file, extracts
nothing and fails the job. A verified cached file is reused by a retry.

The archive is extracted in-process with the shared archive code: absolute paths, parent
traversal, links that escape the folder and a total extracted size above 16 GiB are
rejected. A bare `.exe` asset is copied into the folder as is. `filesToAdd` entries are
created as empty files when extraction did not produce them.

Progress is reported on the `ports:progress` event, coalesced to at most four updates per
second. `engine:snapshot` carries phase changes and results, not progress ticks. The
worker keeps running while the window is hidden.

### Supplied files

A file is read once, with SHA-1 and SHA-256 computed in the same pass, with progress and
cancellation between chunks of at most 8 MiB. A folder must contain every `contains`
marker as a file; its accepted hashes apply to `hash_file`, or to the first marker when
the overlay does not name one. Without accepted hashes, a choice's contents are not
rejected beyond the folder markers above. A choice that fails the hash check names the
accepted versions. When a package-capable slot is filled in folder mode and the chosen
folder directly holds `.pkg` files, the rejection points at the slot's package option
instead of only naming the missing marker. The folder scan and every hash run on the
install worker, never on the UI thread.

An accepted file or folder is copied, never moved:

- `destination` under `app` is copied into the staging folder during the supplied-files
  phase;
- `destination` under `data`, `config` or `localData` is copied during Finalizing, through
  a temporary name that is renamed when complete;
- copies are written under a temporary name, the copy is re-hashed and compared with what
  was accepted, then renamed into place;
- `flag`, `positional` and `env` slots copy nothing. The plan already contains the path,
  flag or environment value.

A failed copy removes what it wrote.

### Console packages

When the slot declares `from_package` and the user chooses packages, the pinned tool is
prepared under `<data_dir>/ports/tools/<id>/<tag>/`: its GitHub release asset is
downloaded, checked against the overlay SHA-256 and extracted into a sibling `tool/`
folder. A checksum mismatch fails before a process is created. When the overlay sets
`from_package.needs_update`, the install plan refuses a choice that has only the base
package; the modal states which update is required.

The tool runs without a shell, with no console window and inside a Windows job object (a
process group elsewhere) so cancelling or quitting kills its process tree. Its working
directory is the staging folder. Its arguments come only from the overlay template:
`{package}`, `{update}` and `{out}` are replaced with canonicalized paths, each as its own
argument, and no other braces are allowed. Combined stdout and stderr keep the last
64 KiB for the failure details. A single run is stopped after six hours by default, so a
hung tool cannot hold the install worker; the timeout and cancellation are polled every
25 ms and either one kills the whole process tree. If the output looks like an encrypted
retail package, the job fails with a message that GameNode ships no keys.

A tool that takes one package per run is run twice when the slot has an update. The base
extracts straight into the slot's output folder. The update extracts into
`.gamenode-update-<slot id>` in the staging folder, never inside the game folder, and
GameNode then overlays it: every update file replaces or joins the base at the same
relative path, new folders are created, and nothing is deleted or copied except the few
update files themselves. The temporary folder is removed after the merge and on any
failure. The merged folder is validated once with exactly the same marker and hash rules
as a user-supplied folder; the two intermediate trees are not validated, because either
one alone may lack the slot's markers. A template that contains `{update}` keeps the
single-run behaviour for a tool that merges the update itself.

Both extracted trees are treated as untrusted. A symbolic link, a reparse point, or any
path that would resolve outside the game folder fails the job instead of being merged,
and cancellation is checked between entries.

A slot that copies into the port folder is extracted straight to its destination inside
the staging folder, so a multi-gigabyte dump is not copied twice. A slot passed by flag,
positional argument or environment variable is extracted to
`.gamenode-slot-<slot id>` inside the port folder and that final path is passed to the
port.

### Awaiting an executable and registration

After Finalizing, the installer looks for the executable the registration will launch: the
user's explicit pick, else the overlay `launcher` or the first upstream preferred Windows
executable, then the remaining launchers. Each candidate must be a safe relative path and
an existing file inside the install folder.

If none exists, the job enters `AwaitingExecutable`, keeps its complete folder and leaves
the worker free for the next job. The interface asks the user to pick an `.exe` inside the
install folder. The pick must be a relative `.exe` path; its links are resolved and must
stay inside the folder. A rejected pick leaves the job waiting for another one. On the
next start, recovery keeps such a job and the runner registers it again, so the pick or a
cancel still works after a restart.

An overlay `launcher` replaces the upstream preferred list as well as the executable, so a
missing overlay launcher is not retried against the upstream names; the install waits for
the user's pick instead.

At the commit point the host reads the executable's volume and file identity, builds the
DRM-free `Registration` (title, absolute executable, install folder as root and working
directory, recipe arguments, launchers and gameplay), and writes the registration, the
provenance row and the completed job in one SQLite transaction. Only then does the job
count as installed.

### Cancel, failure and restart recovery

Cancellation is a shared flag checked between chunks of at most 8 MiB and, for a running
extractor, a kill of its process tree. The job moves through `Cancelling` to `Cancelled`,
removes every journaled path newest first plus its staging folder, and registers nothing.
A failure does the same and records the reason and the capped tool output for the failure
details. Verified cached downloads are never journaled and survive both.

Quitting during a job ends it as `Interrupted` with a reason. At the next start, recovery
runs before the install worker:

- an unfinished job that waits for an executable pick keeps its complete folder and phase;
- a job whose registration was committed is marked completed and keeps its entry,
  provenance and files;
- any other unfinished job has its journaled paths and staging folder removed, keeps its
  cached downloads, and is marked `Interrupted` with **Retry**.

**Retry** reuses the stored plan with a new job id and staging folder, so it does not need
to re-plan or re-ask for the provided files. The setup window therefore does not show the
slot pickers for a retry; start a new install to use different files.

### Library entry, provenance and launch

The installed port appears in the library as a DRM-free entry. Port provenance lives
beside the registration in `port_installations`: registration id, catalog id, slug, port
name, installed version, install folder, environment map and job id. It has no foreign key
to the registration table, so **Remove from library** keeps the provenance row and every
installed file; if the same executable is added again, the provenance is relinked.

On launch, the environment map from provenance is added to the inherited environment and
the registration's arguments are used as stored: recipe arguments first, then the user's
own. The install folder is the game root and working directory.

After a completed install, the overlay's `gamenode_game_id` is passed to the local matcher
as the strongest kind of evidence. Without an overlay id, the upstream game title is
passed as title evidence, and the usual conservative rules decide whether to match. A
choice the user made still wins.

## Safety rules

- **Verified releases only by default.** Install uses the release the upstream verified,
  or the overlay's pinned release. A withdrawn release is never installed; the detail pane
  shows the withdrawal reason. A pre-release-only entry still installs its verified
  pre-release and is labelled as such. An entry with no verified release shows why Install
  is unavailable.
- **Linux can use a one-time fallback build.** When the verified release has no installable
  Linux asset, the app offers the newest stable Linux build from
  `ports/fallback-releases.toml`, generated once by
  `scripts/scrape-fallback-releases.py`. The setup asks before using it, the download is
  checked against the GitHub SHA-256 recorded in the table, and the catalog's verified
  release always wins when it has an installable Linux asset. The table is a temporary
  unblock, not a second catalog; regenerate it only when needed.
- **Changed checksums need confirmation.** A file whose verified checksum changed upstream
  has only an unverified checksum; the install asks first and then checks the download
  against that checksum. A scan-flagged file asks first and names the engine count.
- **Every download is verified before use.** Release assets and extraction tools are
  fetched over HTTPS and checked against their SHA-256. A mismatch deletes the file,
  extracts nothing and fails the job.
- **Extraction tools are pinned.** A tool is fixed by tag, asset name and SHA-256 in the
  overlay. A hash mismatch fails before any process starts. Updating a pin is an overlay
  change, not an application release.
- **Archives are extracted defensively.** Absolute paths, parent traversal, links that
  escape the folder and an extracted size above 16 GiB are rejected. A failed extraction
  removes what it wrote.
- **The install folder is checked.** It must be new or empty, must not be a registered
  game folder or sit inside one, and must have room for the download, its extraction
  estimate and the supplied files.
- **No content distribution.** GameNode downloads only the port project's own release and
  a pinned extraction helper. It ships no game data, keys, firmware or decryption
  material. Guided setup requires the user's own file or folder and validates it against
  the recipe's markers and known hashes when it has them; GameNode never downloads,
  searches for or suggests a source of game content. An encrypted retail package is
  reported and not extracted.
- **No upstream writes.** Install, cancel and failure never send a report, review, check
  or other write request to the catalog upstream.

### Malware gate: possible hardening

The scan verdict is upstream metadata (VirusTotal's verdict, carried on each release
asset); GameNode does not scan files itself. Only `flagged` currently needs a
confirmation, and confirming installs the file anyway. These are possible improvements,
recorded here so they are not mistaken for tasks of the Linux change:

- **Treat `warning` as a gate.** Needs data on how often the upstream reports it; gating a
  common heuristic verdict would mostly teach users to tick the box unread.
- **Link the scan report.** The plan already carries the scan URL, but the detail pane and
  the setup modal only show the engine count. Expose it in `PortReleaseView` and open it
  as an external link, restricted to HTTPS on the scan provider's host because the URL is
  untrusted catalog metadata.
- **Show an unknown verdict.** `missing` and `pending` currently look the same as clean;
  a neutral "no scan available" badge would be more honest.
- **Re-evaluate at install time.** The catalog snapshot can be up to a day old, so the
  verdict shown may not be the current one when the job starts.
- **Keep the verdict tied to the checksum.** Make sure the scan shown belongs to the exact
  file hash the plan will download.
- **Optional local scan or reputation lookup.** ClamAV, Windows Defender, YARA and a
  VirusTotal hash lookup each carry costs (signature size and updates, Windows packaging,
  scan time on large archives, API limits and privacy). A hash-only lookup is the cheapest
  middle ground; a local engine is a larger, ongoing maintenance commitment.

Changing any of these behaviors needs its own OpenSpec change; they are not part of
`add-pc-port-catalog` or `add-linux-pc-port-catalog`.

## Download cache: possible relocation

The release archive and the pinned extraction tools are cached under
`<data_dir>/ports/cache`: `%LOCALAPPDATA%\GameNode\Desktop` on Windows and
`~/.local/share/gamenode-desktop` on Linux. The path is fixed. Settings → Tools shows
its size and offers **Clear cache**, but neither platform can move it.

A user can install a large port (including the game files copied into its folder) on
another volume by choosing the parent folder, yet the download cache still lives on the
system drive. A future change could let Settings choose the cache folder, or default it
to the volume of the install parent. This is recorded as an improvement, not a task of
the Linux change.

## Self-updating ports

Some ports, including Lantern Engine, update themselves through their own launcher.
GameNode does not update, overwrite, reverify or repair the files of an installed port
after the install completes. A port that replaces its own files keeps its registration and
library entry, and GameNode never restores the files it changed.

When the catalog's verified release is newer than the installed version, the detail pane
says an update is available and links to the project page. It does not reinstall over the
install folder, and there is no automatic port update. Use the project's own updater, then
keep playing the same library entry.

The DRM-free repair flow still applies: if the executable moved, **Locate executable** in
Game settings repairs the registration without changing its identity. The host also
records the launch executable's file identity at install time and rechecks it before
launch. If a self-update replaces that executable file, the launch is refused as a changed
target and **Locate executable** repairs it. On Windows, files overwritten in place keep
their identity (volume serial and file index) and launch normally. On Linux the identity
is device + inode, so an in-place rewrite, `touch` or `chmod` keeps launching; the execute
bit is checked separately, and a replaced file asks for repair.

## Linux scope

Change: `openspec/changes/archive/2026-11-29-add-linux-pc-port-catalog` (archived 2026-11-29). The read-only "Coming Soon" phase has
been replaced by native installs, which are not yet usable end to end. Task numbers below
refer to that change's `tasks.md`.

What works on Linux:

- `PortPlatform::supports_installs()` is true on Windows and Linux; the service starts the
  catalog worker and the install runner on Linux. macOS has neither.
- The `EXPLORE → PC ports` destination is shown on signed-in Linux builds
  (`?platform=linux` in the UI mock).
- A persisted platform filter (**All**, **Native Linux**, **Windows-only**) is shown on
  Linux only.
- The platform rule lives in the view: Linux lists Linux or Windows entries, so Linux-only
  entries appear and Windows-only entries stay visible and blocked with a Proton note
  (task 3.1).
- Availability starts `declared` from `supportedOS` and becomes `native` or `blocked` when
  the release details load; a Linux entry whose release has no Linux asset is blocked with
  its own reason, and the platform filter moves it to Windows-only (task 1.1).
- Recipe copies follow XDG on Linux: `config` uses `$XDG_CONFIG_HOME`, `data` and
  `localData` use `$XDG_DATA_HOME`; Windows keeps `%APPDATA%`/`%LOCALAPPDATA%` (tasks 2.2,
  3.10). Existing installs are not migrated.
- Install is enabled for a reviewed native entry; the Linux folder and file pickers now use the
  Tauri dialog plugin, with a typed-path fallback when no picker opens (task 2.7).
- The detail pane, the setup modal and the malware confirmation select the platform's
  asset (task 3.3).
- Asset selection filters to an installable format before ranking architecture, so an
  unsupported package format cannot win over an AppImage (task 3.4).
- tar archives install on Linux with the same checks and mode handling as zip/7z, including
  tar.gz, tar.xz, tar.zst and tar.bz2; a `.deb` is unpacked from its `data.tar.*` member without
  running package scripts (tasks 2.1 and 2.15).
- An AppImage, `.bin` or architecture-suffixed/extensionless executable is copied into the
  install folder, made executable and registered (end-to-end runner test).
- A zip or 7z Linux port installs and registers even when the archive records no execute
  bit; a recorded zip mode is kept and the registered executable gets `0o755` (task 3.5).
- `.run`, `.rpm`, `.flatpak` and `.snap` are refused; an extensionless Linux asset is a bare
  executable (tasks 3.9, 2.12 and 2.13).
- Preferred executables match case-insensitively on Linux, and a placed AppImage/bare asset is
  used when no preferred name exists; the overlay launcher and gameplay executables are per
  platform (tasks 3.6, 3.7).
- Guided setup runs on Linux only for a recipe marked `linux_reviewed`; a required
  package-only slot is blocked with the console-extraction reason, and the setup modal
  offers only the extracted folder (tasks 2.3, 3.8).
- The Windows PS4 package extractor is never run on Linux; a `Packages` source is refused
  at plan time.

### Install format preference

Settings → Ports remembers how a Linux port install should be taken: *Automatic* (default),
*AppImage* or *Extracted files*. The choice only breaks ties between assets the host can already
install and that carry a checksum; it never changes the release, the asset filter, the architecture
ranking or availability. When the release has no asset of the chosen kind, selection prefers a
checksummed asset and otherwise falls back to *Automatic*, so a preferred format never blocks an
install. *Extracted files* covers every archive the installer unpacks: zip, 7z, tar, tar.gz/tgz,
tar.xz/xz, tar.zst/zst, tar.bz2/bz2 and deb; a bare executable is neither kind. The detail pane and
the install plan share the same selector, so the asset named in the pane is the one installed.
Windows ignores the preference and keeps its ranking.

### Copy search

Settings → Ports also holds the copy search, on by default with Downloads suggested, so the install
dialog offers it without a first visit to Settings. The player lists up to ten
folders the search may read; Downloads is listed and enabled as a suggestion, and any other folder
must be added. An unchecked folder is never read, even when it sits inside a checked one, which is
how the player excludes a subfolder. The host refuses a repeated folder, a symbolic link, the
filesystem root and `/proc`, `/sys` and `/dev`; folders on other disks are allowed.

A search runs only when the player asks for one slot's copy and reads only the enabled folders. It
stops at depth 6 and 100 000 entries per folder, keeps the best 20 candidates for the whole search,
and never stops a folder's walk because another reached its limit. Every directory is read once
(device and inode), symbolic links are never followed, hidden directories are skipped, and the
GameNode data folder, `.gamenode-partial` folders and `.gamenode-copy-*` files are never offered.
Nothing is written, no result is persisted, and no path reaches the logs; only counts do.

One search runs at a time for the whole application; a new request cancels the running one and
discards its results. The player selects a candidate by its opaque id, never by path, and the host
re-checks it before the normal slot validation. A checksum rejection reads exactly like a manual
pick. The panel shows a busy state with Cancel while the search runs; it does not show a progress
bar. The search panel also lists every effective folder — the GameNode defaults and the ones the
player added — with an enable toggle, a remove action and *Add folder*; a change saves the list and
re-runs the search in place, and Settings keeps the same editing.

**Mock check (2026-12-05).** `VITE_UI_MOCK=1` with `?platform=linux` showed the Ports topic only on
Linux, the install-format control, and `/home/player/Downloads` as the suggested folder with the
switch on. Guided setup of the Linux fixture offered *Search my folders* without opening Settings;
the search returned `/home/player/Dumps/game-iso.iso`, and selecting it filled the slot with no page
error. The native packaged acceptance with real folders stays with the later acceptance record; the
mock path is synthetic.

### Guided recipes need no per-recipe review

Earlier builds blocked a guided recipe until the overlay marked it `linux_reviewed` (design D14).
Since 2026-11-29 the host installs any guided recipe whose required slots accept direct files or
folders. The slot markers, the accepted hashes and the user's confirmation are the checks; a manual
review of every Windows-authored recipe does not scale. The overlay keeps `linux_reviewed` as an
advisory record only, not a gate.

A required slot that only the Windows console extractor can produce still blocks the entry with the
console-extraction reason. Release-only entries never needed a review.

## Linux fallback releases

The Quiver catalog is authoritative. A verified release can still be a Windows-only build (Astro
Bot's `v1.2.30` was such a hotfix), leaving Linux with no install even though the project publishes
a Linux build. `ports/fallback-releases.toml` is a one-time snapshot of each project's newest
stable release with a Linux asset, embedded with `include_str!` like the overlay.

The app consults it only on Linux, only when the verified release has no installable asset, and
only after the user ticks *Use this build even though the catalog has not verified it* in the
setup. Each fallback asset carries GitHub's SHA-256 and is verified before extraction. When the
catalog verifies a release with an installable Linux asset, the catalog release wins and the
fallback is ignored; the table never overrides a working verified release.

Regenerate it manually when the catalog changed and the block list is stale:

```sh
python3 scripts/scrape-fallback-releases.py
```

The script reads `docs/linux-port-blocked.md`, asks Quiver for each repository, scrapes GitHub's
latest stable release pages (HTML, no API quota) and writes the TOML. It skips source, SDK, debug
and non-x86_64 assets, and assets without a digest. Review the diff before rebuilding the app.

The overlay's README-derived `edition` notes are recoverable too: `scripts/data/edition-notes.json`
records the 546 exact notes and `python3 scripts/restore-overlay-edition-notes.py` puts them back
into `ports/overlay.toml` without re-scraping. The overlay file itself is versioned, so git history
is the first recovery path.

Known gaps:

- ~~The detail pane says *"This port does not need any files from you"* whenever the catalog
  recipe declares no setup slots.~~ Fixed: the sentence now says the recipe asks for no files and
  that a port which rebuilds the game from the player's own disc asks for it on first run, and the
  overlay's `edition` note is rendered as a warning in the detail pane. Entries whose upstream
  recipe is empty while the project README requires a dump are corrected with an `edition` note,
  because neither the overlay nor the upstream can add a setup slot for a file the port reads
  itself. The 2026-11-29 sweep marked 546 such entries; the evidence per entry (repository and the
  matched README sentence) is in [`linux-port-edition-notes.md`](linux-port-edition-notes.md).

## Implementation notes and spec divergences

These points record where the code behaves differently from the change specs, or where a
detail needs a qualification:

- **Spec divergence: a failing release response does not remove the entry.** The listing
  snapshot has no releases; they are fetched lazily. An entry whose detail or release
  request fails stays listed, and its detail pane or Install reports that the release
  information is unavailable. The catalog spec's scenario that omits such an entry is not
  how the lazy design can behave.
- **Spec divergence: a folder's accepted hashes apply to one file.** The spec says a
  folder's "marker hashes" match; the code hashes exactly one file, `hash_file` or the
  first `contains` entry, with both SHA-1 and SHA-256.
- **Spec divergence: a replaced self-updated executable needs repair.** The spec scenario
  says the library entry still launches after a port updates itself. The code rechecks the
  executable's file identity at launch, so a replacement is refused until **Locate
  executable** repairs the registration. Rewriting the file in place normally keeps
  working.
- **Spec divergence: a second installation has no catalog action.** The spec says
  installing the same entry into another folder creates a separate installation. The data
  model allows it (each job has its own registration and provenance), but once an entry is
  installed its detail pane offers **Open in library**, not a second Install.
- **Implementation note: the overlay's `edition` note is not displayed yet.** It is parsed,
  validated and merged onto the entry, but the current view model and detail pane do not
  render it.
- **Implementation note: `title_id` and `needs_update` are display and gating data.** The
  host does not read package metadata to verify them. `needs_update` is enforced while the
  install is planned: a base-only package choice is refused. The extracted folder is checked
  like any supplied folder: its `contains` markers, and accepted hashes when the recipe
  lists them. Without hashes, the port decides whether it can run that dump.
