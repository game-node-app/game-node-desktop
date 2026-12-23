# Proposal

**What happened:** partly carried. A plugin can read, list, write and delete inside a folder that
the user chose with `files.request`, and a link that leads out of it is refused
(`openspec/specs/desktop-plugin-permissions/spec.md`). Missing: the supervised delivery of one named
file with a digest that the user approves.

## Why

Third-party plugins can already fetch bytes (`network.fetch`) and write files (`files.write`), but
there is no supervised contract for the case that matters most: a plugin fetching a file the user
owns — a game backup, an ISO, a portable installer — and handing it to GameNode so an install or a
provider flow can use it. Ports needs this today for guided-setup assets; a GOG-style provider or an
open-source game plugin needs the same primitive tomorrow.

The host must not turn into a download manager, an installer or an executor. It should provide the
parts only the host can: a destination the **user** chooses, a first-use consent that names the
plugin and the risk, a partial file that survives restarts, an integrity result the user can read,
a place where the user sees and cancels deliveries, and a free-space guarantee on both the
destination volume and GameNode's download cache.

## What Changes

- **A delivery API for plugins (`sources.deliver`).** `Prepare` gives the plugin a token and the
  absolute path of a partial file under the user-chosen folder; the plugin writes that file
  itself. `Heartbeat` reports progress and tells the plugin when the user cancelled. `Complete`
  starts a host job that verifies what it can and promotes the file; `Resume` continues after a
  restart; `Cancel` keeps or discards the partial; `List` shows the plugin's deliveries. One
  delivery is one file, one destination, one result. Protocols and origins are entirely the
  plugin's business.
- **The path is coordination, not isolation.** Plugins are native, unsandboxed processes. The
  contract decides where the host expects the file and what it promotes; it does not stop a plugin
  from writing elsewhere, and the docs and consent say so.
- **Verification levels, never overstated.** The host verifies a delivered file by default and the
  user can turn that off for a delivery. The plugin may declare a checksum computed at the source
  as SHA-256, SHA-1 or MD5; the host computes the same algorithm, plus SHA-256 always, and compares.
  A SHA-256 match is `Verified`; an MD5 or SHA-1 match is `Checksum matched`, labelled with the
  algorithm; otherwise `Size checked` or `Unverified`. A NAS without a hash list is a supported,
  labelled case. A declared size is always checked, because it costs nothing.
- **Resume for large files.** The partial lives, by default, in a hidden folder inside the
  destination and is never offered as a source; the user may send it to another scratch folder,
  on another volume if they prefer. After a restart the plugin asks for the same token and
  continues. A partial expires seven days after its last activity; the user is warned 48 hours
  before, and partials are removed only with confirmation.
- **A deliveries screen.** The user sees every delivery (active, paused, near expiry, expired, on
  an unavailable volume) with its plugin, file, size on disk and state, and can cancel or remove
  it. The plugin learns about a cancellation from its next `Heartbeat`, `Resume` or `Complete`.
- **Free-space preflight, and a recheck only where bytes still move.** `Prepare` refuses to start
  when a volume the delivery writes to cannot hold what is still missing plus a reserve capped at
  2 GiB; when the OS cannot report free space the user is asked whether to continue. `Complete`
  rechecks the destination only when promotion copies across volumes. Deliveries reserve against
  each other per volume, and the reservations are rebuilt after a restart.
- **A concurrency cap the user controls.** Four active deliveries per plugin by default; at the
  limit the user can allow one more, or raise the cap for that plugin in its settings.
- **Cache preflight.** The verified download cache that serves catalog assets and extractors
  refuses to start a download its volume cannot hold, instead of failing mid-stream with `ENOSPC`,
  and stops a transfer that grows past the size it declared.
- **First-use consent.** The first delivery by a plugin shows who is delivering, that the origin,
  license and integrity are the plugin's and the user's responsibility, the verification level
  available, and that GameNode does not provide, index or endorse the content. The acceptance is
  remembered per plugin and profile and shown again when the plugin's permissions change.
- **Nothing else.** The host does not install, extract, register, execute or set an executable bit.
  Those remain with the plugin (via the existing provider and install APIs) or with the user.

## Capabilities

### New Capabilities

- `desktop-file-delivery`: the plugin-facing delivery contract, its states, resume, cancellation
  and verification rules, the deliveries screen, the free-space checks on the destination and the
  download cache, and the first-use consent.

### Modified Capabilities

None.

## Impact

- Plugin protocol: a new `Sources` service (`Prepare`, `Heartbeat`, `Resume`, `Complete`,
  `Cancel`, `List`), a `sources.deliver` capability, a new API minor with its feature descriptor,
  and a `delivery_tokens` field on `PortInstallRequest`.
- `crates/app/src/plugin_host/resources/`: a new resource handler and a `Complete` job on the
  existing jobs service, plus persisted deliveries in the plugin store.
- `crates/platform/src/storage.rs`: the existing `free_space` helper is reused; a volume identity
  helper and a small space policy (reserve, unknown size, unknown free space) are added beside it.
- `crates/platform/src/download.rs` and the ports installer: `CachedDownloadRequest` gains the
  expected size; the cache volume is checked before a catalog download starts.
- `ui`: consent dialog, destination picker reuse, the deliveries screen and banner, delivery states
  and the space error with its actions (choose another folder, clear the cache), en and pt-BR
  strings.
- Ports becomes the first consumer: a delivered file can be offered as a guided-setup source.
- `add-linux-port-install-options`: its copy search must skip delivery partials (`.gamenode-partial`).
- Docs: the plugin development guide and `docs/pc-ports.md` gain the responsibility split and the
  verification vocabulary.
