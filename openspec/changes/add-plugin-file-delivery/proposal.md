# Proposal

## Why

Third-party plugins can already fetch bytes (`network.fetch`) and write files (`files.write`), but
there is no supervised contract for the case that matters most: a plugin fetching a file the user
owns — a game backup, an ISO, a portable installer — and handing it to GameNode so an install or a
provider flow can use it. Ports needs this today for guided-setup assets; a GOG-style provider or an
open-source game plugin needs the same primitive tomorrow.

The host must not turn into a download manager, an installer or an executor. It should provide the
parts only the host can: a destination the **user** chooses, a first-use consent that names the
plugin and the risk, a partial file that survives restarts, an integrity result the user can read,
and a free-space guarantee on both the destination volume and GameNode's download cache.

## What Changes

- **A delivery API for plugins (`sources.deliver`).** `Prepare` gives the plugin a token and a
  partial path under the user-chosen folder; `Complete` verifies what it can and promotes the file
  atomically; `Resume` continues after a restart; `Cancel` keeps or discards the partial; `List`
  shows resumable deliveries. One delivery is one file, one destination, one result. Protocols and
  origins are entirely the plugin's business.
- **Verification levels, never overstated.** The host verifies a delivered file by default and the
  user can turn that off for a delivery. When it runs, the host computes the file's SHA-256 and
  compares it with a hash the plugin computed at the source (`Verified`); otherwise it reports
  `Size checked` or `Unverified`. A NAS without a hash list is a supported, labelled case.
- **Resume for large files.** The partial lives, by default, in a hidden folder inside the
  destination and is never offered as a source; the user may send it to another scratch folder,
  on another volume if they prefer. After a restart the plugin asks for the same token and
  continues; partials warn the user 48 hours before expiry and are removed only with confirmation.
- **Free-space preflight, twice.** `Prepare` refuses to start when the destination volume cannot
  hold the declared file plus a reserve capped at 2 GiB; when the OS cannot report free space the
  user is asked whether to continue. `Complete` rechecks before promotion, because a long transfer
  can consume the space it was granted. Concurrent deliveries on the same volume reserve against
  each other.
- **A concurrency cap the user controls.** Four deliveries per plugin by default; at the limit the
  user can allow one more, or raise the cap for that plugin in its settings.
- **Cache preflight.** The verified download cache that serves catalog assets and extractors
  refuses to start a download its volume cannot hold, instead of failing mid-stream with `ENOSPC`.
- **First-use consent.** The first delivery by a plugin shows who is delivering, that the origin,
  license and integrity are the plugin's and the user's responsibility, the verification level
  available, and that GameNode does not provide, index or endorse the content. The acceptance is
  remembered per plugin and profile and shown again when the plugin's permissions change.
- **Nothing else.** The host does not install, extract, register, execute or set an executable bit.
  Those remain with the plugin (via the existing provider and install APIs) or with the user.

## Capabilities

### New Capabilities

- `desktop-file-delivery`: the plugin-facing delivery contract, its resume and verification rules,
  the free-space checks on the destination and the download cache, and the first-use consent.

### Modified Capabilities

None.

## Impact

- Plugin protocol: a new `Sources` service, a `sources.deliver` capability and a new API minor with
  its feature descriptor.
- `crates/app/src/plugin_host/resources/`: a new resource handler, plus persisted prepared
  deliveries in the plugin store.
- `crates/platform/src/storage.rs`: the existing `free_space` helper is reused; a small space
  policy (reserve, unknown size, unknown free space) is added beside it.
- `crates/platform/src/download.rs` and the ports installer: the cache volume is checked before a
  catalog download starts.
- `ui`: consent dialog, destination picker reuse, delivery states and the space error with its
  actions (choose another folder, clear the cache).
- Ports becomes the first consumer: a delivered file can be offered as a guided-setup source.
- Docs: the plugin development guide and `docs/pc-ports.md` gain the responsibility split and the
  verification vocabulary.
