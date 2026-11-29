# Design

## Context

See `proposal.md` - Why. Relevant current state:

- Plugins can write only through `files.write` into user-approved roots, and fetch only over HTTPS
  to user-approved origins (`network.fetch`). There is no supervised "deliver a file" flow.
- The host already measures free space: `gamenode_platform::storage::free_space(path)` uses
  `statvfs` on Unix and `GetDiskFreeSpaceExW` on Windows and returns `None` when the OS cannot
  answer. The ports planner refuses an install without room (`space_estimate`, with
  `EXTRACTED_SIZE_ESTIMATE = 2`).
- Ports guided setup accepts plugin-provided sources today, but only as file handles; there is no
  destination, resume or verification vocabulary around them.
- Provider plugins already have `ProviderHost` (login/secret), `LibrariesCreate`, `AddRoot` and
  `GamesRegisterContent`, so installing and registering a game stays outside this change.

## Goals / Non-Goals

**Goals**

- A small contract with an explicit owner for every decision: plugin (source, transport, origin
  hash), user (destination, scratch folder, verification, consent, cap overrides), host
  (destination approval, resume scratch space, verification, space).
- A space guarantee that fails before a 30 GB transfer, not halfway through it.
- A file that survives restarts without the host implementing any protocol.

**Non-Goals**

- Download queue, scheduling, bandwidth control or retries.
- Any protocol or origin mediation: the host never talks to the plugin's source.
- Installing, extracting, registering or executing the delivered file.
- Multi-file deliveries; a multi-part backup is N deliveries coordinated by the plugin.
- TOFU hash memory (considered, deferred; see Open Questions).

## Decisions

### D1. Delivery is a file handoff, not an install

The result is `{ path, size, sha256?, verification, verification_disabled }`. Consumers act: ports
offers it as a guided-setup source and copies it into the recipe destination; a provider plugin
installs it and registers the game with the existing library APIs. Keeping install and delivery
apart is what makes the endpoint usable by GOG-style and open-source plugins without turning the
host into an installer.

*Alternative considered:* letting the plugin declare a recipe slot and having the host place the
file. Rejected: it couples a generic contract to `desktop-port-install` and hands the host
placement responsibility it does not want.

### D2. The user owns the destination; the partial is a user-visible choice

`Prepare` opens the host folder picker for the destination. The partial lives, by default, in
`<destination>/.gamenode-partial/<source_id>/`. A second choice in the same dialog offers another
scratch folder — the user's own "more space" or "faster disk" — which the host remembers as the
last used option, not as a silent default.

Two consequences:

- Same-volume scratch: promotion is an atomic rename.
- Different-volume scratch: promotion is copy → fsync → rename inside the destination, and the
  space check covers **both** volumes. The extra copy is the price of the faster disk and must be
  visible in the dialog ("o arquivo será copiado para o destino ao concluir").

The plugin may only propose a single file name. The host validates the name (one component, no
separators, not `.`/`..`), the destination (exists, writable, inside the approved pick), and the
partial (regular file, not a symlink).

### D3. Resume is a persisted token, not a host transfer loop

A prepared delivery is stored with its token, plugin, profile, destination, scratch folder,
partial path, declared size and hash, state (`prepared`, `transferring`, `completed`, `abandoned`)
and timestamps. `Resume(token)` returns the same partial path after a restart; `List` shows
resumable entries. `Cancel(keep_partial)` either keeps the partial for a later resume or removes it.
A partial expires seven days after its last write; D9 defines what happens then.

The seven days are a resume window, not a storage policy: every write resets the clock, so only
abandoned or paused transfers age. Seven days covers a NAS transfer resumed over a weekend without
holding a 30 GB partial for a month. The 48-hour warning (D9) leaves two days to act before the
host starts asking; deletion still needs confirmation, so the number sets when the conversation
starts, not when the file disappears. Seven days and 48 hours are confirmed product values and live
as constants beside the expiry check, not in three places.

The host never implements Range, chunking, or protocol retries: the plugin owns the wire.

*Alternative considered:* host-managed downloads with `Range`/`If-Range` for catalog assets. That
exists for releases and stays there; it is a different contract with a different owner.

### D4. Verification is a default the user can turn off, and a hash is only worth what it compares

The delivery dialog carries a checked **"Verificar arquivo após recebê-lo"** option. When it runs:

| Compared | Level |
| --- | --- |
| plugin's source hash vs host's destination hash | `verified` |
| declared size only | `size` |
| nothing | `none` |

A source hash is meaningful only because the plugin computed it **at the origin**; the host
recomputes at the destination and compares. Hashing one side only produces a fingerprint, not a
proof — the UI says so. A declared size that does not match fails the delivery the same way a hash
mismatch does. When the user unchecks verification, the host skips the read entirely and
the result reports `verification_disabled` with the strongest level still available (size or none).
The ports install still hashes the supplied file against `accepted`, so turning it off is not a way
around a recipe's pins.

*Alternative considered:* always hashing, with no opt-out. Rejected for a 100 GB file on a slow NAS:
the user should be able to trade time for verification, knowingly.

### D5. Space policy: declared size plus a capped reserve, checked twice

```
required(size) = size + min(max(512 MiB, size / 20), 2 GiB)
```

- Declared size missing: require at least 1 GiB and label the delivery *size unknown*.
- Free space unavailable from the OS: ask the user "Não foi possível verificar o espaço livre,
  continuar?" and proceed only on confirmation. The cache does **not** get this prompt (D7).
- `Prepare` checks the destination (and the scratch folder when it differs); `Complete` checks
  again immediately before promotion.
- The 2 GiB cap keeps a 100 GB file from demanding 5 GB of headroom it does not need.

### D6. Reservations are per volume; concurrency is per plugin and user-controlled

An in-memory ledger keyed by the volume that holds each path a delivery will write to (the scratch
folder and the destination; one key when they are the same) holds the required bytes for that
delivery's size — the 1 GiB floor when undeclared, so repeated unknown-size prepares cannot bypass
the check. `Prepare` refuses when `free - reserved < required` on either volume. Entries are
released on completion, cancellation or expiry. The ledger is advisory: another process can still
consume the space, which is exactly why `Complete` rechecks.

Independently, a plugin may have at most **four** deliveries in progress. At the limit the host
offers *allow this one once* — which does not change the cap and still passes the volume check — or
*raise the cap for this plugin*; the raised value persists in the plugin's settings and can be
changed there. The cap is about a plugin flooding the host with tokens; the ledger is about actual
disk.

### D7. The cache volume is checked before every core download

`ensure_cached_download` runs the same policy against the cache directory before the first byte:
`required(asset_size)`. A failure is a typed error with required/available bytes and a clear-cache
action. Unknown free space on the cache volume refuses; there is no "continue anyway" for a
host-managed download, because the host would be the one failing mid-stream. Extraction space is
still the existing target-volume check (`space_estimate(asset, supplied)`).

### D8. Consent is a stored acceptance, not a dialog every time

The first `Prepare` by a plugin in a profile shows the consent before the folder picker. The
acceptance is stored with the plugin id, profile epoch, permission revision and text version, and
is shown again when either the permission revision or the text version changes. Declining aborts
without recording. The consent names the publisher, states that verification is on by default and
can be turned off, and carries the responsibility split.

### D9. Expiring partials are surfaced, never deleted silently

At 48 hours before expiry the delivery enters a "near expiry" state; the host shows a yellow banner
across the top of the window and the plugin page. Opening the banner shows the delivery list:
plugin, file name, size on disk, time left, state. Removal always goes through a confirmation
dialog; an expired partial stays listed as expired until the user confirms. Only a partial whose
plugin was uninstalled may be cleaned by the maintenance pass without a prompt, and that rule is
recorded in the audit trail.

*Alternative considered:* silent deletion at expiry. Rejected: the partial may be the only copy of a
multi-hour transfer.

### D10. API shape and versioning

A new `Sources` service with `Prepare`, `Resume`, `Complete`, `Cancel`, `List`, behind the
`sources.deliver` capability and a new third-party API minor with a feature descriptor. Requests
carry `ServiceContext`; `Complete` and `Cancel` carry the mutation envelope with idempotency keys so
a retry cannot promote twice. There is no stream and no queue: one call, one file.

## Risks / Trade-offs

- **Cross-volume scratch doubles the final write** → the dialog says so, and both volumes are
  checked; the default is same-volume, where promotion is a rename.
- **A plugin fills the disk** → per-volume reservations, the per-plugin cap, and the `Complete`
  recheck.
- **Unknown free space accepted on a network mount** → the transfer can still fail mid-way; the
  plugin reports it, the partial stays resumable, and nothing is promoted.
- **Verification turned off** → the file carries no host hash; ports still verifies against
  `accepted`, and the UI labels the delivery as unverified everywhere it appears.
- **Banner fatigue** → only near-expiry and expired partials produce it, and the dialog is the only
  place to remove them.
- **A malicious plugin can still write through `files.write`** → this change does not create that
  hole; consent and audit make the delivery path explicit instead of implicit.

## Migration Plan

No data migration. The new capability is denied by default; existing plugins see nothing until they
declare `sources.deliver`. A prepared delivery whose plugin is disabled or removed becomes
*abandoned*; its partial is surfaced and then removed with confirmation (or by the uninstalled
plugin rule). Rolling back removes the service; partials are removed with the same prompt.

## Open Questions

- **TOFU hash memory for hash-less sources.** Agreed as a later change, with this shape: a
  per-plugin option, off by default, that records the SHA-256 of the first delivery from a chosen
  key and stops a later delivery under that key when the hash differs, plus an explicit manual
  reset ("this is a new legitimate copy") that records the new hash. It lets a NAS user without a
  hash list notice a file that changed after they accepted it. It is not in v1 because the key is a
  product decision — plugin + declared file name is spoofable by the plugin, origin + name is
  unavailable when the plugin declares no origin, and destination + name breaks when the user picks
  another folder — and it needs a retention rule and a clear statement that it cannot vouch for the
  first copy, only that it has not changed since. Until then the delivery reports
  `Size checked`/`Unverified` with the computed hash, and the catalog's `accepted` hashes remain
  the only real pin.
- Whether progress is reported through the host (a `Progress` call) or left to the plugin's own UI.
  The contract works without it; the banner and `List` cover the states that matter.
