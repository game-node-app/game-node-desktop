# Design

## Context

See `proposal.md` - Why. Relevant current state:

- Plugins are native processes. Process supervision is lifecycle management, not an OS sandbox
  (`docs/plugin-development.md`); permissions bound what the host API does for a plugin, not what
  the process can touch on disk.
- The files API (`files.read`/`files.write`) hands plugins opaque handles inside user-approved
  roots of one game installation, at most 4 MiB per write call. It is not a channel for a 30 GB
  transfer, and a user-picked delivery folder is not one of its roots.
- The host already measures free space: `gamenode_platform::storage::free_space(path)` uses
  `statvfs` on Unix and `GetDiskFreeSpaceExW` on Windows, walks up to the nearest existing
  ancestor and returns `None` when the OS cannot answer. There is no volume identity helper yet.
- The ports planner refuses an install without room (`space_estimate`, with
  `EXTRACTED_SIZE_ESTIMATE = 2`) and counts the cached download against the target volume.
- `ensure_cached_download` downloads into a unique `.part.<pid>_<n>` file and deletes it on any
  failure: there is no HTTP `Range` resume anywhere in the host today. `CachedDownloadRequest`
  carries no expected size.
- Ports guided setup accepts plugin-provided sources today as `supplied_file_handles` resolved
  through `files.read` approvals (`resolve_port_sources`), reviewed by the user as a
  `PortPluginRequest`.
- Host jobs (`plugin_host::jobs`) already give plugins a job id with progress, cancellation and a
  final outcome; `PortInstall` returns a `JobReply`.
- Provider plugins already have `ProviderHost` (login/secret), `LibrariesCreate`, `AddRoot` and
  `GamesRegisterContent`, so installing and registering a game stays outside this change.

## Goals / Non-Goals

**Goals**

- A small contract with an explicit owner for every decision: plugin (source, transport, origin
  checksum, writing the partial), user (destination, scratch folder, verification, consent, cap
  overrides, cancellation), host (destination approval, partial location, verification, space,
  state).
- A space guarantee that fails before a 30 GB transfer, not halfway through it, without asking for
  the same bytes twice.
- A file that survives restarts without the host implementing any protocol.
- A contract a GOG-style plugin can use with the checksums its source actually publishes.

**Non-Goals**

- Download queue, scheduling, bandwidth control or retries.
- Any protocol or origin mediation: the host never talks to the plugin's source.
- Installing, extracting, registering or executing the delivered file.
- Multi-file deliveries; a multi-part backup is N deliveries coordinated by the plugin.
- Sandboxing the plugin process.
- TOFU hash memory (considered, deferred; see Open Questions).

## Decisions

### D1. Delivery is a file handoff, not an install

The result is `{ path, size, sha256?, declared_checksum?, verification, verification_disabled }`.
Consumers act: ports offers it as a guided-setup source and copies it into the recipe destination;
a provider plugin installs it and registers the game with the existing library APIs. Keeping
install and delivery apart is what makes the endpoint usable by GOG-style and open-source plugins
without turning the host into an installer.

*Alternative considered:* letting the plugin declare a recipe slot and having the host place the
file. Rejected: it couples a generic contract to `desktop-port-install` and hands the host
placement responsibility it does not want.

### D2. The plugin writes the partial itself; the path is coordination, not isolation

`Prepare` returns the token and the **absolute path of the partial file**. The plugin opens and
writes that file with its own I/O. Streaming the bytes through the host was considered and
rejected: the host would carry every byte of a 100 GB transfer to enforce a boundary that does not
exist, because an unsandboxed plugin can already write anywhere its user can.

What the host does enforce is what it **promotes**: only the partial at the path it issued, only
as a regular file (not a symlink, not empty), only into the folder the user picked, only after
`Complete`. The plugin development guide and the consent say plainly that the path is not a
sandbox.

The plugin SHALL close every handle to the partial before calling `Complete`. On Windows an open
handle makes the promotion fail with a sharing violation; the host reports a typed `PartialInUse`
error and keeps the delivery resumable instead of retrying in a loop.

### D3. The user owns the destination; the partial is a user-visible choice

`Prepare` opens the host folder picker for the destination. The partial lives, by default, in
`<destination>/.gamenode-partial/<partial_id>/<name>.part`, where `partial_id` is a random
identifier the host derives when it issues the token (never the token itself and never anything
the plugin chose). On Windows the `.gamenode-partial` folder also gets the `HIDDEN` attribute, and
paths are created with the long-path form so the extra components cannot hit `MAX_PATH`.

A second choice in the same dialog offers another scratch folder — the user's own "more space" or
"faster disk" — which the host remembers per profile as the last used option, not as a silent
default.

- Same-volume scratch: promotion is an atomic rename.
- Different-volume scratch: promotion copies to `<destination>/.<name>.gamenode-copy-<partial_id>`,
  fsyncs the file and the folder, then renames it to the final name. The extra copy is the price
  of the faster disk and must be visible in the dialog ("the file will be copied to the
  destination when it completes"). A leftover `.gamenode-copy-*` file from a crash is removed at
  startup, because the partial it came from is still intact.

The plugin may only propose a single file name. The host validates the name with the same rule as
`files.write` (one component, no separators, not `.`/`..`, no reserved characters or device
names), the destination (exists, writable, inside the approved pick) and the partial (regular
file, not a symlink).

Partials are never sources. Every host path that offers files to the user or to a consumer — the
guided-setup pickers, plugin source resolution, `files.list`, and the copy search of
`add-linux-port-install-options` — skips `.gamenode-partial` folders and `.gamenode-copy-*` files.

### D4. States, activity and resume

A delivery is persisted with its token, plugin, profile, destination, scratch folder, partial
path, declared name/size/checksum, verification choice, state and timestamps (created, last
activity). States:

| State | Meaning | Counts toward cap | Holds reservation |
| --- | --- | --- | --- |
| `prepared` | Token issued, nothing reported yet | yes | yes |
| `transferring` | The plugin reported activity | yes | yes |
| `completing` | The `Complete` job is running | yes | yes |
| `paused` | Cancelled with the partial kept, or a `Complete` that failed | no | yes |
| `abandoned` | Its plugin is disabled | no | yes |
| `unavailable` | The volume holding the partial is not mounted | no | no |
| `expired` | Past its expiry, waiting for the user | no | no |
| `completed` | Promoted; terminal | no | no |
| `cancelled` | Discarded; terminal | no | no |

Transitions:

- `prepared → transferring` on the first `Heartbeat` or `Resume`.
- `transferring → completing` on `Complete`; `completing → completed` when the job promotes, or
  `completing → paused` when it fails (hash, size, space, collision declined, `PartialInUse`). The
  partial is always kept on failure.
- any non-terminal → `paused` when the user or the plugin cancels with *keep partial*; → `cancelled`
  when they discard it.
- `paused → transferring` on `Resume` by the owning plugin. When the user paused it (D7), the host
  asks the user before resuming, so a plugin cannot undo a cancellation on its own.
- any non-terminal → `abandoned` when the plugin is disabled; `abandoned → paused` when it is
  re-enabled. A removed plugin's deliveries follow D10.
- any non-terminal → `unavailable` when the partial's volume is missing at startup or on access;
  back to its previous state when the volume returns. The expiry clock stops while unavailable.
- `prepared`, `transferring`, `paused`, `abandoned` → `expired` per D10.

**Activity.** The host cannot see the plugin's writes, so *last activity* is the latest of: a
`Heartbeat`, a `Resume`, and the partial's modification time when the host reads it (at startup,
on `List`, and on the expiry pass). `Heartbeat(token, bytes_written)` is cheap, carries no data,
updates the deliveries screen, and is the call through which a plugin learns it was cancelled
(D7).

**Resume.** `Resume(token)` returns the same partial path and the current partial size after a
restart. `List` returns the plugin's own non-terminal deliveries. The host never implements
`Range`, chunking, or protocol retries: the plugin owns the wire. (The host's own cache download
does not resume either; D9 only adds a space check to it.)

### D5. Verification is a default the user can turn off, and a checksum is only worth what it compares

The delivery dialog carries a checked **"Verify the file after receiving it"** option. The plugin
may declare a checksum as `{ algorithm, value }` with `algorithm` one of `sha256`, `sha1`, `md5`
— the algorithms real sources publish (GOG's installer manifests carry MD5, for example). When
verification runs, the host reads the file once, computing the declared algorithm (if any) and
SHA-256 in the same pass:

| Compared | Level | Label |
| --- | --- | --- |
| declared SHA-256 matches | `verified` | Verified |
| declared SHA-1 or MD5 matches | `checksum_matched` | Matches the plugin's checksum (MD5) |
| declared size matches, no checksum | `size` | Size checked |
| nothing declared | `none` | Unverified |

A declared checksum is a claim: it is meaningful only if the plugin computed or obtained it **at
the origin**. A plugin that hashes the file it just downloaded proves nothing beyond transport, and
the host cannot tell the difference; the labels therefore always say whose checksum matched, never
that the content is authentic. SHA-1 and MD5 are not collision-resistant, which is why they never
reach `verified`.

A declared size is always checked with a `stat` before anything else, whether or not verification
is enabled; a mismatch fails the delivery the same way a checksum mismatch does. When the user
unchecks verification, the host skips the read entirely and the result reports
`verification_disabled` with `size` or `none`. The ports install still hashes the supplied file
against `accepted` (D11), so turning verification off is not a way around a recipe's pins.

*Alternative considered:* SHA-256 only. Rejected: a GOG-style plugin would never get past *Size
checked* even though its source publishes a usable checksum.

*Alternative considered:* always hashing, with no opt-out. Rejected for a 100 GB file on a slow NAS:
the user should be able to trade time for verification, knowingly.

### D6. `Complete` is a host job

`Complete(token)` validates the token synchronously and returns a `JobReply` from the existing jobs
service; everything slow runs in the job on a worker: the size check, the hash, the space recheck
(D8), the collision prompt, the copy across volumes and the rename. The plugin follows progress
and the outcome through the jobs API, and cancelling the job leaves the delivery `paused` with its
partial. `Complete` carries the mutation envelope with an idempotency key, so a retried call
returns the same job instead of promoting twice.

When the final name already exists, the job asks the user before replacing it and waits; declining
ends the job with a typed `NameTaken` outcome and the delivery `paused`, so the plugin can propose
another name in a new delivery or the user can pick another folder.

### D7. Cancellation and the deliveries screen

The host owns a **Deliveries** screen (opened from the plugin's page, from the banner of D10 and
from the main window's activity area) listing every non-terminal delivery of the profile: plugin,
file name, destination, size on disk, declared size when known, state, last activity and time to
expiry. Each row offers *Cancel* with the keep/discard choice; expired and abandoned rows offer
*Remove* behind a confirmation.

A user cancellation changes the state immediately. The plugin learns about it from its next
`Heartbeat` or `Complete`, which return a typed `DeliveryCancelled` error while the delivery stays
paused by the user (or is cancelled); the plugin SHALL stop writing to the partial when it receives
it. A `Resume` of a delivery the user paused opens a host confirmation ("Resume this delivery?");
declining returns `DeliveryCancelled`, accepting continues as a normal resume. A `Resume` of a
`cancelled` delivery is refused. A discarded partial is deleted after the
state change; if a misbehaving plugin writes it again, the host does not promote it (the token is
terminal) and the expiry pass treats the file as an orphan of a removed delivery (D10).

The screen is the only place a user cancels; there is no event stream to the plugin.

### D8. Space policy: what is still missing plus a capped reserve

```
required(size) = size + min(max(512 MiB, size / 20), 2 GiB)
remaining(delivery) = required(declared size, or the 1 GiB floor) − current partial size
```

- Declared size missing: the 1 GiB floor stands in for the size, and the delivery is labelled
  *size unknown*.
- Free space unavailable from the OS: ask the user "GameNode could not read the free space here.
  Continue anyway?" and proceed only on confirmation. The cache does **not** get this prompt (D9).
- `Prepare` checks every volume the delivery writes to (the scratch folder and, when different,
  the destination) against `remaining`.
- `Complete` rechecks only where bytes still move. Same volume: promotion is a rename and needs no
  new space; the job only confirms that the partial and the destination still exist. Across
  volumes: the destination must hold `required(actual partial size)` before the copy starts.
- The 2 GiB cap keeps a 100 GB file from demanding 5 GB of headroom it does not need.

### D9. Reservations are per volume and survive restarts; concurrency is per plugin

An in-memory ledger keyed by **volume identity** holds, for each delivery that holds a reservation
(D4), its `remaining` bytes on each volume it writes to (one entry when scratch and destination
share a volume). Volume identity is a new platform helper beside `free_space`: `st_dev` of the
nearest existing ancestor on Unix, the volume path name (`GetVolumePathNameW`) on Windows.

`Prepare` refuses when `free − reserved < remaining` on any of its volumes. The ledger is rebuilt
from the persisted deliveries at startup, using each partial's current size, before any `Prepare`
is accepted. Entries are released when a delivery leaves a reserving state. The ledger is
advisory: another process can still consume the space, which is exactly why the cross-volume
`Complete` rechecks.

Independently, a plugin may have at most **four** deliveries in `prepared`, `transferring` or
`completing`. At the limit the host offers *allow this one once* — which does not change the cap and
still passes the volume check — or *raise the cap for this plugin*; the raised value persists per
plugin and profile in the plugin's settings and can be changed there. The cap is about a plugin
flooding the host with tokens; the ledger is about actual disk.

At most one `Prepare` dialog per plugin is open at a time; a second `Prepare` while one is pending
is refused with `ABORTED`. A dialog left unanswered closes after the host's existing approval
timeout (`APPROVAL_TIMEOUT`) and counts as a decline.

### D10. Expiry is surfaced, never silent

A delivery in `prepared`, `transferring`, `paused` or `abandoned` expires seven days after its last
activity (D4). The seven days are a resume window, not a storage policy: any activity resets the
clock, so only abandoned or paused transfers age. Seven days covers a NAS transfer resumed over a
weekend without holding a 30 GB partial for a month. Seven days and 48 hours are confirmed product
values and live as constants beside the expiry check, not in three places.

At 48 hours before expiry the delivery is *near expiry* (a flag, not a state); the host shows a
yellow banner across the top of the window and on the plugin page, with a count, that opens the
Deliveries screen. An expired partial stays listed as `expired` until the user confirms its
removal.

The only removals without a prompt: partials of a plugin that was **uninstalled**, and orphaned
files of a delivery already `cancelled` (D7). Both are recorded in the audit trail.

*Alternative considered:* silent deletion at expiry. Rejected: the partial may be the only copy of a
multi-hour transfer.

### D11. Ports as the first consumer

`PortInstallRequest` gains `delivery_tokens` beside `supplied_file_handles` (together at most 16).
A token is accepted only if it belongs to the calling plugin and profile, is `completed`, and the
caller holds `sources.deliver`; the host resolves it to the delivered path and produces the same
`PortPluginSource` review as a file handle.

The completed delivery records its SHA-256 (when verification ran) with the file's identity
(device and inode or volume and file index, size, modification time). Guided setup reuses that
hash when the identity is unchanged instead of reading a large file a second time, and recomputes
it otherwise. The recipe's `accepted` hashes stay the final gate at every verification level.

### D12. The cache volume is checked before every core download

`CachedDownloadRequest` gains `expected_size: Option<u64>` (the release asset size, or the tool's
pinned size). `ensure_cached_download` runs the space policy against the cache directory before the
first byte, with the 1 GiB floor when the size is unknown. When the cache and the install target
share a volume, the planner's `space_estimate` and the cache requirement are checked together
against one free-space reading instead of each passing alone. A transfer that grows past
`expected_size` stops and its part file is removed.

A failure is a typed error with required/available bytes and a clear-cache action. Unknown free
space on the cache volume refuses; there is no "continue anyway" for a host-managed download,
because the host would be the one failing mid-stream.

### D13. Consent is a stored acceptance, not a dialog every time

The first `Prepare` by a plugin in a profile shows the consent before the folder picker. The
acceptance is stored with the plugin id, profile epoch, grant revision and text version, and is
shown again when either the grant revision or the text version changes. Declining aborts without
recording. The consent names the plugin and its publisher, states that verification is on by
default and can be turned off, states that the plugin writes the file itself and is not sandboxed,
and carries the responsibility split.

### D14. API shape, versioning and audit

A new `Sources` service with `Prepare`, `Heartbeat`, `Resume`, `Complete`, `Cancel` and `List`,
behind the `sources.deliver` capability and a new third-party API minor with a feature descriptor.
Requests carry `ServiceContext`; `Complete` and `Cancel` carry the mutation envelope with
idempotency keys. `Heartbeat` is not a mutation and is rate-limited to one call per second per
token (extra calls return the current state without updating it).

Each state change is audited with the plugin id, destination, scratch folder, declared size,
declared checksum algorithm, computed SHA-256 (when present) and verification level — never the
source location, URLs or credentials.

All user-facing strings are written in English with pt-BR translations, like the rest of the UI.

## Risks / Trade-offs

- **The plugin is not sandboxed** → the delivery path is a convention it can ignore; the host only
  promises what it promotes, and says so in the docs and the consent.
- **Cross-volume scratch doubles the final write** → the dialog says so, the destination is
  rechecked before the copy, and the default is same-volume, where promotion is a rename.
- **A plugin fills the disk** → per-volume reservations rebuilt at startup, the per-plugin cap, and
  the cross-volume recheck.
- **Unknown free space accepted on a network mount** → the transfer can still fail mid-way; the
  plugin reports it, the partial stays resumable, and nothing is promoted.
- **A plugin keeps writing after a discard** → the token is terminal, nothing is promoted, and the
  orphan is cleaned and audited.
- **Weak checksums** → MD5/SHA-1 never reach *Verified*; ports still pins with `accepted`.
- **Verification turned off** → the file carries no host hash; ports still verifies against
  `accepted`, and the UI labels the delivery as unverified everywhere it appears.
- **Banner fatigue** → only near-expiry and expired partials produce it.

## Migration Plan

No data migration. The new capability is denied by default; existing plugins see nothing until they
declare `sources.deliver`. Rolling back removes the service; partials are listed for removal with
the same confirmation.

## Open Questions

- **TOFU hash memory for hash-less sources.** Agreed as a later change, with this shape: a
  per-plugin option, off by default, that records the SHA-256 of the first delivery from a chosen
  key and stops a later delivery under that key when the hash differs, plus an explicit manual
  reset ("this is a new legitimate copy") that records the new hash. It is not in v1 because the
  key is a product decision — plugin + declared file name is spoofable by the plugin, origin + name
  is unavailable when the plugin declares no origin, and destination + name breaks when the user
  picks another folder — and it needs a retention rule and a clear statement that it cannot vouch
  for the first copy, only that it has not changed since. Until then the delivery reports
  `Size checked`/`Unverified` with the computed hash, and the catalog's `accepted` hashes remain
  the only real pin.
