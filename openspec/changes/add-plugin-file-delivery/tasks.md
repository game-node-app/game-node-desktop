# Tasks

## 1. Space policy

- [ ] 1.1 Add one space policy used by delivery and downloads: `required(size) = size + min(max(512 MiB, size/20), 2 GiB)`, `remaining = required − current partial size` (saturating), a 1 GiB floor when the size is unknown, and a typed `InsufficientSpace { required, available, scope }` where `scope` is `Destination`, `Scratch` or `Cache`. Verify with unit tests for the formula, the 2 GiB cap, the floor, a partial already holding bytes, and overflow at `u64::MAX`.
- [ ] 1.2 Add the two unknown rules: free space unavailable asks the user to confirm before a delivery but refuses a cache download; an undeclared size uses the 1 GiB floor. Verify with tests for confirm/decline, the cache refusal and the floor.
- [ ] 1.3 Add a volume identity helper beside `free_space` in `crates/platform/src/storage.rs` (`st_dev` of the nearest existing ancestor on Unix, `GetVolumePathNameW` on Windows, `None` when unknown). Verify with tests that two folders on one temp volume share an identity and that a missing path resolves through its ancestor.
- [ ] 1.4 Add the per-volume reservation ledger keyed by volume identity, holding each reserving delivery's `remaining` bytes once per volume, with reserve/release, `remaining(volume)` for `Prepare`, and a rebuild from persisted deliveries and current partial sizes at startup before any `Prepare`. Verify with tests for two deliveries exceeding one volume, a delivery whose scratch and destination differ, release on completion, cancel and expiry, and a restart with a paused half-written delivery.
- [ ] 1.5 Make the policy call the existing `gamenode_platform::storage::free_space` (statvfs / GetDiskFreeSpaceExW), including a path whose volume cannot be measured. Verify with unit tests on a temp directory and with an injected unknown reader.

## 2. Delivery contract and persistence

- [ ] 2.1 Add the `Sources` service (`Prepare`, `Heartbeat`, `Resume`, `Complete`, `Cancel`, `List`), the `sources.deliver` capability, the API minor and its feature descriptor, the declared checksum message (`algorithm` = `sha256` | `sha1` | `md5`, `value`), mutation envelopes and idempotency keys on `Complete` and `Cancel`, and `Complete` returning a `JobReply`. Verify with a proto round-trip test and a capability test that a plugin without it is refused.
- [ ] 2.2 Persist deliveries (plugin, profile, destination, scratch folder, partial id and path, declared name/size/checksum, verification choice, state, created and last-activity timestamps). Verify with tests for a token from another plugin or profile being refused without revealing the delivery.
- [ ] 2.3 Implement the state machine of design D4 (`prepared`, `transferring`, `completing`, `paused`, `abandoned`, `unavailable`, `expired`, `completed`, `cancelled`) with terminal tokens refused. Verify with a table-driven test of every allowed transition and that every other transition is refused, including plugin disable/enable and a missing volume at startup.
- [ ] 2.4 Add the activity and expiry rules: last activity is the latest of heartbeat, resume and the partial's modification time when read; seven days after it a reserving delivery expires, 48 hours before that it is *near expiry*; the clock stops while `unavailable`. Verify with a clock-injected test at 4 days 23 hours (not near), 5 days 1 hour (near), 7 days 1 hour (expired), and a heartbeat resetting the clock.

## 3. Host handler

- [ ] 3.1 Implement `Prepare`: consent on first use, one pending dialog per plugin with the existing approval timeout, destination picker, scratch folder choice (default `.gamenode-partial/<partial_id>` inside the destination, `HIDDEN` attribute and long-path form on Windows; another folder offered with the "will be copied at completion" note), file-name validation with the `files.write` rule, the verification option defaulted on, the space check on every volume with the unknown-space confirmation, reservations and the per-plugin cap; return the token and the absolute partial path. Verify with tests for a plugin-supplied path ignored, invalid name, a second pending dialog refused, timeout as decline, insufficient space on either volume, unknown space confirmed and declined, and a successful prepare.
- [ ] 3.2 Implement `Heartbeat(token, bytes_written)`: update activity and progress, move `prepared` to `transferring`, rate-limit to one update per second per token, and return the typed `DeliveryCancelled` error for a delivery cancelled or paused by the user. Verify with tests for the first heartbeat, the rate limit and the cancelled reply.
- [ ] 3.3 Implement the `Complete` job on a worker: `stat` the partial (reject symlink, non-regular or empty file, check the declared size always), hash SHA-256 plus the declared algorithm in one read when verification is enabled, compare, recheck space only for a cross-volume promotion, ask before replacing an existing name, then promote by rename (same volume) or by copy to `.<name>.gamenode-copy-<partial_id>` + fsync of file and folder + rename (another volume). Map a sharing violation to `PartialInUse`. Every failure leaves the partial and moves the delivery to `paused`. Verify with tests for SHA-256 match (`verified`), MD5 match (`checksum_matched`), size-only, nothing declared, checksum and size mismatch, verification disabled skipping the read but not the size check, same-volume completion on a nearly full volume, cross-volume space lost, a name collision declined, an idempotent retry returning the same job, and job cancellation leaving `paused`.
- [ ] 3.4 Implement `Resume`, `Cancel(keep_partial)` and `List`, returning the same partial path and current size after a restart, the stored scratch folder, and only the caller's non-terminal deliveries; a `Resume` of a delivery the user paused asks the user first. Verify with tests for resume after a simulated restart, keep versus discard, a user-paused resume accepted and declined, and a terminal token refused.
- [ ] 3.5 Remove leftover `.gamenode-copy-*` files at startup and orphaned partials of `cancelled` deliveries on the maintenance pass, auditing each removal. Verify with tests for both cases and for a partial of a live delivery left untouched.
- [ ] 3.6 Exclude `.gamenode-partial` folders and `.gamenode-copy-*` files from guided-setup pickers, plugin source resolution and `FilesList`. Verify with a test per path that a partial is never offered.
- [ ] 3.7 Audit each state change with the plugin id, destination, scratch folder, declared size, declared checksum algorithm, computed SHA-256 (when present) and verification level, never the source location, URLs or credentials. Verify with a test asserting the fields and that no URL or token appears.

## 4. Download cache preflight

- [ ] 4.1 Add `expected_size: Option<u64>` to `CachedDownloadRequest`, fill it from the release asset and the pinned tool size, and stop a transfer that grows past it, removing the part file. Verify with tests for a matching size, an oversized body and an unknown size.
- [ ] 4.2 Check the cache volume with the space policy before `ensure_cached_download` starts a catalog asset or extractor download, with required/available bytes and no continue prompt; when the cache and the install target share a volume, check the cache requirement and `space_estimate` together against one reading. Verify with unit tests with an injected free-space reader for enough, insufficient, unknown, and a shared volume that fits each requirement alone but not both.
- [ ] 4.3 Surface the cache failure in the ports install with the existing clear-cache action and confirm a retry after clearing starts the download. Verify with an engine test that a blocked download leaves no job running and shows the typed reason.

## 5. Concurrency cap and plugin settings

- [ ] 5.1 Enforce four deliveries per plugin in `prepared`, `transferring` or `completing`, returning a typed limit error that carries the current cap and the active deliveries. Verify with tests for the fourth allowed, the fifth refused, paused deliveries not counted, and the limit surviving a restart.
- [ ] 5.2 Allow one extra delivery for the current attempt without changing the cap, and allow raising the cap per plugin and profile, persisted in its settings and editable there. Verify with tests for allow-once not persisting, raise persisting, and the settings value being used by the next prepare.

## 6. Deliveries screen and expiry banner

- [ ] 6.1 Add the deliveries screen, opened from the plugin page, the main window's activity area and the banner, listing plugin, file name, destination, size on disk, declared size, state, last activity and time to expiry, with *Cancel* (keep/discard) and, for expired or abandoned rows, *Remove* behind a confirmation. Verify with component tests for the list contents, cancel keep and discard, and remove confirmed and dismissed.
- [ ] 6.2 Add the yellow warning banner shown while any delivery is near expiry or expired, on the main window and the plugin page, with a count, opening the deliveries screen. Verify with component tests for no deliveries (hidden), one near expiry and one expired.
- [ ] 6.3 Add the rule that only partials of an uninstalled plugin are cleaned without a prompt, recorded in the audit trail. Verify with a test for the uninstalled case and one for a disabled plugin's delivery staying listed as `abandoned`.

## 7. UI

- [ ] 7.1 Add the first-use consent with publisher, the not-sandboxed statement, expected verification, responsibility text and decline path, stored per plugin/profile epoch/grant revision/text version. Verify with component tests for first use, decline, acceptance and re-display after a grant change.
- [ ] 7.2 Add the destination and scratch dialog with the "Verify the file after receiving it" checkbox checked by default, the cross-volume note and the *size unknown* label. Verify with component tests for the default checkbox, the note on another volume and unknown size.
- [ ] 7.3 Add the verification labels (*Verified*, *Checksum matched (MD5/SHA-1)*, *Size checked*, *Unverified*, *verification disabled*) wherever a delivery appears. Verify with component tests for each label.
- [ ] 7.4 Add the space states for destination, scratch and cache: required/available bytes, the folder, and the actions *choose another folder*, *clear cache*, *retry*, plus the unknown-space confirmation. Verify with component tests for each action and for a retry that succeeds after the error clears.
- [ ] 7.5 Add en and pt-BR strings for the consent, dialogs, states, labels, banner, deliveries screen and errors. Verify with the i18n key-parity test and a pt-BR render of the deliveries screen.

## 8. Ports as the first consumer

- [ ] 8.1 Add `delivery_tokens` to `PortInstallRequest` (at most 16 sources together with `supplied_file_handles`), accepted only for completed deliveries of the calling plugin and profile with `sources.deliver`, resolved to the same `PortPluginSource` review as a file handle. Verify with tests for an accepted token, another plugin's token refused, a non-completed token refused, and both paths producing the same review.
- [ ] 8.2 Record the delivery's SHA-256 with the file identity (device and inode or volume and file index, size, modification time) and reuse it in guided setup when the identity is unchanged; hash again otherwise. Keep the recipe's `accepted` hashes as the final gate. Verify with an engine test where a size-only delivery is accepted by a slot without hashes and refused by a slot whose `accepted` hash differs, and one where a modified file is hashed again.
- [ ] 8.3 Keep the existing plugin-source behaviour for file handles unchanged. Verify with the existing ports plugin-source tests still passing.
- [ ] 8.4 Keep the copy search of `add-linux-port-install-options` skipping `.gamenode-partial` folders and `.gamenode-copy-*` files (its requirement *Copy search skips hidden and app-data folders and delivery partials* and task 2.1). Verify with that change's copy-search tests, and add the skip in this change if the copy search lands first.

## 9. Documentation

- [ ] 9.1 Document the delivery contract in the plugin development guide: the partial path as coordination and not a sandbox, closing the file before `Complete`, destination and scratch ownership, states, heartbeat and cancellation, resume, the verification option and declared checksums (SHA-256, SHA-1, MD5 and what each level means), space rules (remaining bytes, reserve cap, unknown space, cache refusal), the concurrency cap and the explicit non-goals. Verify the document matches the spec scenarios.
- [ ] 9.2 Document in `docs/pc-ports.md` how a delivered asset reaches a guided-setup slot, the verification labels and the cache space rule. Verify the text matches the implemented strings.

## 10. Integration verification

- [ ] 10.1 Run `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app` and `pnpm --dir ui test --run` with the new tests included.
- [ ] 10.2 Drive the flow with `VITE_UI_MOCK=1 pnpm --dir ui dev`: consent, destination and scratch, verification on/off, MD5 label, unknown size, unknown space, cancel/keep/discard from the deliveries screen, resume after reload, the cap prompt and the expiry banner.
- [ ] 10.3 Confirm `cargo fmt --all --check` and `cargo clippy --locked -p gamenode-core -p gamenode-platform -p gamenode-app` are clean.

## Workflow follow-up

- The new service changes the third-party plugin API surface; bump the API minor and publish the feature descriptor before enabling the capability for any plugin.
- A real large-file resume (a multi-gigabyte file interrupted by a restart), a cross-volume promotion, a Windows sharing violation on an open partial and an unplugged external disk belong to a packaged run, not to this change's automated tests.
- TOFU hash memory is a later change with the agreed shape: per-plugin option, off by default, manual reset. Do not add it here.
