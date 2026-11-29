# Tasks

## 1. Space policy

- [ ] 1.1 Add one space policy used by delivery and downloads: `required(size) = size + min(max(512 MiB, size/20), 2 GiB)`, a 1 GiB floor when the size is unknown, and a typed `InsufficientSpace { required, available, scope }` where `scope` is `Destination` or `Cache`. Verify with unit tests for the formula, the 2 GiB cap, the floor and overflow at `u64::MAX`.
- [ ] 1.2 Add the two unknown rules: free space unavailable asks the user to confirm before a delivery but refuses a cache download; an undeclared size uses the 1 GiB floor. Verify with tests for confirm/decline, the cache refusal and the floor.
- [ ] 1.3 Add the per-volume reservation ledger keyed by the volume that holds each path a delivery will write to, recording the required bytes or the 1 GiB floor, with reserve/release and a `remaining(volume)` used by `Prepare`. Verify with tests for two deliveries exceeding one volume, a delivery whose scratch and destination differ, release on completion, cancel and expiry.
- [ ] 1.4 Make the policy call the existing `gamenode_platform::storage::free_space` (statvfs / GetDiskFreeSpaceExW), including a path whose volume cannot be measured. Verify with unit tests on a temp directory and with an injected unknown reader.

## 2. Delivery contract and persistence

- [ ] 2.1 Add the `Sources` service (`Prepare`, `Resume`, `Complete`, `Cancel`, `List`), the `sources.deliver` capability, the API minor and its feature descriptor, with mutation envelopes and idempotency keys on `Complete` and `Cancel`. Verify with a proto round-trip test and a capability test that a plugin without it is refused.
- [ ] 2.2 Persist prepared deliveries (plugin, profile, destination, scratch folder, partial path, declared name/size/hash, state, timestamps) with states `prepared`, `transferring`, `completed`, `abandoned` and lookup for `Resume`/`List`. Verify with tests for state transitions, a token from another plugin or profile being refused, and idempotent `Complete`.
- [ ] 2.3 Add the expiry state: seven days after the last write a delivery expires, and 48 hours before that it becomes *near expiry*; on expiry it stays listed until confirmed. Verify with a clock-injected test at 4 days 23 hours (not near), 5 days 1 hour (near) and 7 days 1 hour (expired).

## 3. Host handler

- [ ] 3.1 Implement `Prepare`: consent on first use, destination picker, scratch folder choice (default hidden inside the destination; another folder offered with the "will be copied at completion" note), file-name validation, the verification option defaulted on, the space check on both volumes with the unknown-space confirmation, reservations and the per-plugin cap. Verify with tests for a plugin-supplied path ignored, invalid name, insufficient space on either volume, unknown space confirmed and declined, and a successful prepare.
- [ ] 3.2 Implement `Complete`: stat the partial, reject a symlink, non-regular or empty file, hash on a worker when verification is enabled, compare source hash/size, recheck space on every involved volume, then promote by rename (same volume) or copy + fsync + rename (another volume). Verify with tests for hash match, size-only, nothing declared, mismatch keeping the partial, verification disabled skipping the read, space lost during transfer, cross-volume promotion and a name collision prompting instead of overwriting.
- [ ] 3.3 Implement `Resume`, `Cancel(keep_partial)` and `List`, including the `transferring` state after a restart, the stored scratch folder, and the refusal to offer a partial as a delivered source. Verify with tests for resume after a simulated restart, keep versus discard, and `List` omitting completed and expired entries.
- [ ] 3.4 Audit each state change with the plugin id, destination, scratch folder, declared size, computed hash (when present) and verification level, never the source location or credentials. Verify with a test asserting the fields and that no URL or token appears.

## 4. Download cache preflight

- [ ] 4.1 Check the cache volume with the space policy before `ensure_cached_download` starts a catalog asset or extractor download, with required/available bytes and no continue prompt. Verify with unit tests with an injected free-space reader for enough, insufficient and unknown.
- [ ] 4.2 Surface the cache failure in the ports install with the existing clear-cache action and confirm a retry after clearing starts the download. Verify with an engine test that a blocked download leaves no job running and shows the typed reason.

## 5. Concurrency cap and plugin settings

- [ ] 5.1 Enforce four concurrent deliveries per plugin, returning a typed limit error that carries the current cap and the active deliveries. Verify with tests for the fourth allowed, the fifth refused, and the limit surviving a restart.
- [ ] 5.2 Allow one extra delivery for the current attempt without changing the cap, and allow raising the cap for the plugin, persisted in its settings and editable there. Verify with tests for allow-once not persisting, raise persisting, and the settings value being used by the next prepare.

## 6. Partial expiry banner and dialog

- [ ] 6.1 Add the yellow warning banner shown while any partial is near expiry or expired, on the main window and the plugin page, with a count. Verify with component tests for no partials (hidden), one near expiry and one expired.
- [ ] 6.2 Add the dialog opened from the banner listing plugin, file name, size on disk, time left and state, with the remove action behind a confirmation. Verify with component tests for the list contents, cancel leaving the partial, and confirm deleting it.
- [ ] 6.3 Add the rule that only a partial whose plugin was uninstalled is cleaned without a prompt, recorded in the audit trail. Verify with a test for the uninstalled case and one for a still-installed plugin staying listed.

## 7. UI

- [ ] 7.1 Add the first-use consent with publisher, expected verification, responsibility text and decline path, stored per plugin/profile/permission revision/text version. Verify with component tests for first use, decline, acceptance and re-display after a permission change.
- [ ] 7.2 Add the destination and scratch dialog with the "Verificar arquivo após recebê-lo" checkbox checked by default, the cross-volume note, the *size unknown* label and the cancel/keep-partial choice. Verify with component tests for the default checkbox, the note on another volume, unknown size, and cancel keeping or discarding.
- [ ] 7.3 Add the space states for destination and cache: required/available bytes, the folder, and the actions *choose another folder*, *clear cache*, *retry*, plus the unknown-space confirmation. Verify with component tests for each action and for a retry that succeeds after the error clears.

## 8. Ports as the first consumer

- [ ] 8.1 Let a completed delivery be offered as a guided-setup source, showing its verification level next to the file and keeping the recipe's `accepted` hashes as the final gate. Verify with an engine test where a size-only delivery is accepted by a slot without hashes and refused by a slot whose `accepted` hash differs.
- [ ] 8.2 Keep the existing plugin-source behaviour for file handles unchanged, so both paths produce the same review. Verify with the existing ports plugin-source tests still passing and one new test that both paths lead to the same `PortPluginSource`.

## 9. Documentation

- [ ] 9.1 Document the delivery contract in the plugin development guide: destination and scratch ownership, resume, the verification option and the origin-hash requirement, space rules (reserve cap, unknown space, cache refusal), the concurrency cap and the explicit non-goals. Verify the document matches the spec scenarios.
- [ ] 9.2 Document in `docs/pc-ports.md` how a delivered asset reaches a guided-setup slot, the verification labels and the cache space rule. Verify the text matches the implemented strings.

## 10. Integration verification

- [ ] 10.1 Run `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app` and `pnpm --dir ui test --run` with the new tests included.
- [ ] 10.2 Drive the flow with `VITE_UI_MOCK=1 pnpm --dir ui dev`: consent, destination and scratch, verification on/off, unknown size, unknown space, cancel/keep, resume after reload, the cap prompt and the expiry banner.
- [ ] 10.3 Confirm `cargo fmt --all --check` and `cargo clippy --locked -p gamenode-core -p gamenode-platform -p gamenode-app` are clean.

## Workflow follow-up

- The new service changes the third-party plugin API surface; bump the API minor and publish the feature descriptor before enabling the capability for any plugin.
- A real large-file resume (a multi-gigabyte file interrupted by a restart) and a cross-volume promotion belong to a packaged run, not to this change's automated tests.
- TOFU hash memory is a later change with the agreed shape: per-plugin option, off by default, manual reset. Do not add it here.
