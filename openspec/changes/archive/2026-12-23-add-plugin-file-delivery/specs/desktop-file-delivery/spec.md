# Spec Delta

## Purpose

Define the contract a plugin uses to hand GameNode a file the user already owns: where it goes, who
writes it, how much of it was verified, how it survives a restart, how the user sees and cancels
it, how much space it is granted, and when a partial is cleaned up. The host delivers a file; it
never installs, executes or endorses what a plugin brings. The same contract owns the space
guarantee for the host's own download cache, because both rules answer one question: is there room
for the bytes this install will obtain?

## ADDED Requirements

### Requirement: A delivery places one user-sourced file

A delivery SHALL produce exactly one file in a folder the user chose. The host SHALL NOT extract, install, register, execute, or set an executable bit on the delivered file. The delivered file SHALL be a regular file; a symbolic link or an empty file SHALL be refused. The result SHALL be its path, size, the verification level and, when verification ran, its SHA-256. Multiple files SHALL require multiple deliveries.

#### Scenario: Single file

- **WHEN** a plugin delivers one file
- **THEN** the result names that file's path and size and nothing else changed on disk

#### Scenario: Installer file

- **WHEN** the delivered file is an installer
- **THEN** the host does not run it or mark it executable

### Requirement: The plugin writes the partial at the path the host issues

Preparing a delivery SHALL return a token and the absolute path of the partial file. The plugin SHALL write that file itself and SHALL close it before completing the delivery. The host SHALL promote only the file at the path it issued for that token. The host SHALL document, and state in the consent, that this path is a coordination point and not a sandbox: the plugin is an unsandboxed process.

#### Scenario: Plugin writes the partial

- **WHEN** the plugin receives a prepared delivery
- **THEN** it writes the file at the returned partial path and the host does not stream the bytes

#### Scenario: Partial still open

- **WHEN** the plugin completes a delivery while it still holds the partial open and the operating system refuses the promotion
- **THEN** the completion fails with a typed *partial in use* error, the partial is kept and the delivery can be completed again

#### Scenario: Another file

- **WHEN** a file other than the issued partial exists in the destination
- **THEN** completing the delivery never promotes that file

### Requirement: The user chooses the destination

The destination folder SHALL come from the user through a host dialog. A plugin SHALL NOT name, choose or create the destination folder; the host MAY open the dialog at the folder the user used last. The delivered file's name SHALL be a single valid path component, validated with the same rule as plugin file writes. At most one delivery dialog per plugin SHALL be open at a time, and an unanswered dialog SHALL close after the host's approval timeout as a decline.

#### Scenario: Plugin proposes a path

- **WHEN** a plugin asks for a delivery into a folder of its own choosing
- **THEN** the host ignores the path and asks the user for a folder instead

#### Scenario: Nested name

- **WHEN** the plugin sends a file name containing a separator or `..`
- **THEN** the delivery is refused before any dialog or write

#### Scenario: Second dialog

- **WHEN** a plugin prepares a delivery while its previous delivery dialog is still open
- **THEN** the second request is refused and no second dialog opens

### Requirement: The partial lives where the user wants it

The partial file SHALL live by default in a hidden `.gamenode-partial` folder inside the destination, under a random identifier the host chooses. The user SHALL be able to choose another scratch folder, on the same volume or another one.

#### Scenario: Default scratch folder

- **WHEN** the user prepares a delivery without changing the scratch folder
- **THEN** the partial is written under a hidden folder inside the destination

#### Scenario: Destination removed

- **WHEN** the destination folder is deleted while the partial exists elsewhere
- **THEN** the delivery fails at completion and the partial is kept

### Requirement: A scratch folder on another volume is copied at completion

A scratch folder on another volume SHALL make the host copy the accepted partial into the destination under a temporary name and then rename it, and the dialog SHALL say that the file will be copied when it completes. A leftover temporary copy from an interrupted promotion SHALL be removed at startup.

#### Scenario: Scratch folder on another volume

- **WHEN** the user chooses a scratch folder on a faster disk
- **THEN** the delivery writes there, and completing it copies the file to the destination before renaming it

#### Scenario: Interrupted copy

- **WHEN** the application stops while copying a partial into the destination
- **THEN** the temporary copy is removed at the next startup and the partial is still there to complete again

### Requirement: Partials are never offered as sources

The host SHALL NOT offer a partial, a `.gamenode-partial` folder or a temporary promotion copy as a file to the user or to any consumer: guided-setup pickers, plugin source resolution, plugin file listings and the port copy search SHALL skip them.

#### Scenario: Copy search

- **WHEN** the port copy search walks a folder that contains a delivery partial
- **THEN** the partial is not among the results

#### Scenario: Kept partial

- **WHEN** a delivery is paused with its partial kept
- **THEN** the partial is not offered as a guided-setup source

### Requirement: A delivery has explicit states

A delivery SHALL be in exactly one of `prepared`, `transferring`, `completing`, `paused`, `abandoned`, `unavailable`, `expired`, `completed` or `cancelled`, with the transitions the design defines. `completed` and `cancelled` SHALL be terminal: a terminal token SHALL NOT be resumed, completed or used to promote a file.

#### Scenario: First activity

- **WHEN** the plugin reports activity on a `prepared` delivery
- **THEN** the delivery becomes `transferring`

#### Scenario: Terminal token

- **WHEN** a plugin completes or resumes a `cancelled` delivery
- **THEN** the host refuses and promotes nothing

### Requirement: A disabled plugin or a missing volume suspends a delivery

A delivery whose plugin is disabled SHALL become `abandoned` and SHALL become `paused` when the plugin is enabled again. A delivery whose partial's volume is missing SHALL become `unavailable`, its expiry clock SHALL stop, and it SHALL return to its previous state when the volume returns.

#### Scenario: Plugin disabled and enabled

- **WHEN** the plugin that owns a `transferring` delivery is disabled and later enabled
- **THEN** the delivery is `abandoned` meanwhile and `paused` afterwards, with its partial intact

#### Scenario: Volume unplugged

- **WHEN** the external disk holding a partial is not mounted at startup
- **THEN** the delivery is `unavailable`, its expiry clock stops, and it returns to its previous state when the disk is back

### Requirement: A delivery can be resumed

A delivery SHALL persist its token, destination, scratch folder, partial path, declared name, size and checksum, verification choice and state. After a restart the owning plugin SHALL be able to resume it and receive the same partial path and the current partial size. A token SHALL be refused for any other plugin or profile.

#### Scenario: Restart mid-transfer

- **WHEN** the application restarts while a delivery is transferring
- **THEN** the delivery is listed as resumable and resuming returns the same partial path and its current size

#### Scenario: Another plugin's token

- **WHEN** a plugin resumes a token issued to another plugin
- **THEN** the host refuses without revealing the delivery

### Requirement: Completing a delivery is a host job

Completing a delivery SHALL return a host job; the size check, hashing, space recheck, collision prompt, cross-volume copy and promotion SHALL run in that job off the UI thread. A retried completion with the same idempotency key SHALL return the same job. Any failure SHALL leave the partial intact and the delivery `paused`. Cancelling the job SHALL leave the delivery `paused`.

#### Scenario: Long hash

- **WHEN** a plugin completes a 100 GB delivery with verification enabled
- **THEN** the call returns a job at once and the plugin follows its progress and outcome through the jobs service

#### Scenario: Retried completion

- **WHEN** the plugin repeats a completion with the same idempotency key
- **THEN** it receives the same job and the file is promoted at most once

### Requirement: Verification runs by default and can be turned off

The host SHALL verify a delivered file by default. The plugin MAY declare a checksum computed at the source as SHA-256, SHA-1 or MD5. When verification runs, the host SHALL compute SHA-256 and, when declared, the declared algorithm in the same read, and compare. The user SHALL be able to turn verification off for a delivery; the host then skips reading the file and reports that verification was disabled and which level it could still check.

#### Scenario: Verification on

- **WHEN** the user keeps verification enabled and the plugin declares a SHA-256 that matches
- **THEN** the result reports *Verified* with that hash

#### Scenario: MD5 source

- **WHEN** the plugin declares an MD5 checksum that matches
- **THEN** the result reports *Checksum matched (MD5)* with the SHA-256 the host computed, never *Verified*

#### Scenario: Verification off

- **WHEN** the user disables verification for a delivery
- **THEN** the host does not read the file and the result says verification was disabled

#### Scenario: No source checksum

- **WHEN** verification is on, the plugin declares no checksum, and the declared size matches
- **THEN** the result reports *Size checked* with the hash the host computed

### Requirement: A declared size is always checked

The host SHALL compare a declared size with the partial's size before promoting it, whether or not verification is enabled, and a mismatch SHALL fail the delivery.

#### Scenario: Size mismatch with verification off

- **WHEN** verification is disabled and the delivered file's size differs from the declared size
- **THEN** the delivery fails and the partial is kept

### Requirement: The verification level is declared and never overstated

The host SHALL report *Verified* only when a declared SHA-256 matches, *Checksum matched* with the algorithm name when a declared SHA-1 or MD5 matches, *Size checked* when only a declared size matches, and *Unverified* when nothing was compared. Labels SHALL say whose checksum matched and SHALL NOT claim the content is authentic. A declared checksum or size SHALL be treated as a claim: a mismatch SHALL fail the delivery.

#### Scenario: Checksum mismatch

- **WHEN** the declared checksum does not match the delivered file
- **THEN** the delivery fails, the file is not promoted and the partial is kept

#### Scenario: Nothing declared

- **WHEN** the plugin declares neither checksum nor size and verification runs
- **THEN** the result reports *Unverified* with the hash the host computed

### Requirement: The user sees and cancels deliveries

The host SHALL provide a deliveries screen listing every non-terminal delivery of the profile with its plugin, file name, destination, size on disk, declared size when known, state, last activity and time to expiry. The user SHALL be able to cancel a delivery there, keeping or discarding the partial.

#### Scenario: Cancel and keep

- **WHEN** the user cancels a transferring delivery and keeps the partial
- **THEN** the delivery becomes `paused` and the partial remains for a later resume

#### Scenario: Cancel and discard

- **WHEN** the user cancels a delivery and discards the partial
- **THEN** the delivery becomes `cancelled`, the partial is deleted, and the token can no longer be resumed or completed

### Requirement: A cancellation reaches the plugin

After a user cancellation the plugin's next heartbeat or completion for that token SHALL return a typed *delivery cancelled* error, and the plugin SHALL stop writing the partial. Resuming a delivery the user paused SHALL require the user's confirmation; resuming a discarded delivery SHALL be refused.

#### Scenario: Heartbeat after cancel

- **WHEN** the user cancels a transferring delivery
- **THEN** the plugin's next heartbeat returns *delivery cancelled*

#### Scenario: Plugin resumes a delivery the user paused

- **WHEN** a plugin resumes a delivery the user cancelled with the partial kept
- **THEN** the host asks the user, and the delivery continues only if the user accepts

#### Scenario: Plugin keeps writing

- **WHEN** a plugin writes the partial again after the user discarded it
- **THEN** nothing is promoted and the file is removed as an orphan, with the removal audited

### Requirement: Activity keeps a delivery alive

A delivery's last activity SHALL be the latest of its plugin's heartbeat, its resume and the partial's modification time when the host reads it. Heartbeats SHALL carry no file data and SHALL be rate-limited per token.

#### Scenario: Heartbeat

- **WHEN** a plugin sends a heartbeat with the bytes written so far
- **THEN** the deliveries screen shows that progress and the expiry clock restarts

### Requirement: Free space is checked before a delivery starts

Before granting a token the host SHALL require, on every volume the delivery writes to, free space for what the delivery still needs: the declared size plus a reserve of the larger of 512 MiB and five percent of the declared size, capped at 2 GiB, minus the bytes the partial already holds. An undeclared size SHALL count as 1 GiB and the delivery SHALL be labelled *size unknown*.

#### Scenario: Enough space

- **WHEN** the destination has the declared size plus the reserve free
- **THEN** the delivery is prepared

#### Scenario: Not enough at prepare

- **WHEN** the destination has less free space than required
- **THEN** the delivery is refused before any file is written, naming the required and available bytes

### Requirement: Unknown free space needs the user's confirmation

When the operating system cannot report free space for a delivery, the host SHALL ask the user whether to continue anyway and SHALL prepare the delivery only on confirmation.

#### Scenario: Unknown free space accepted

- **WHEN** the destination volume cannot report free space and the user confirms continuing
- **THEN** the delivery is prepared and the partial is tracked normally

#### Scenario: Unknown free space declined

- **WHEN** the destination volume cannot report free space and the user declines
- **THEN** nothing is written and the delivery is refused

### Requirement: Promotion rechecks space only when bytes still move

When the partial and the destination share a volume, completing a delivery SHALL promote by rename without requiring new free space. When they are on different volumes, the host SHALL recheck, before copying, that the destination holds the partial's size plus the reserve. A failure SHALL leave the partial intact so the delivery can be completed after the user frees space.

#### Scenario: Same-volume completion on a nearly full disk

- **WHEN** a same-volume delivery completes while the disk has less free space than the file's size
- **THEN** the partial is promoted by rename without a space error

#### Scenario: Space lost during a long transfer

- **WHEN** the destination on another volume no longer has room when the plugin completes the delivery
- **THEN** the file is not promoted, the partial is kept and the error names the required and available bytes

#### Scenario: Retry after freeing space

- **WHEN** the user frees space and the plugin completes the same delivery again
- **THEN** the partial is promoted without transferring it again

### Requirement: Completing a delivery never overwrites a file

When the final name already exists in the destination the host SHALL ask the user before replacing it. Declining SHALL keep both the existing file and the partial and end the completion with a typed *name taken* outcome.

#### Scenario: Name already taken

- **WHEN** a file with the delivered name already exists
- **THEN** the host asks before replacing it and does nothing until the user answers

#### Scenario: Replace declined

- **WHEN** the user declines the replacement
- **THEN** the existing file and the partial are kept and the delivery is not promoted

### Requirement: Deliveries reserve space on their volume

Deliveries in `prepared`, `transferring`, `completing`, `paused` or `abandoned` SHALL reserve the bytes they still need against every volume they will write to, once per volume. A new delivery SHALL be refused when the remaining free space on any of its volumes cannot satisfy it. A reservation SHALL be released when the delivery leaves those states. Reservations SHALL be rebuilt from the persisted deliveries at startup, before any new delivery is prepared.

#### Scenario: Two large deliveries

- **WHEN** two deliveries that together exceed the free space are prepared on one volume
- **THEN** the second is refused while the first still holds its reservation

#### Scenario: Release after completion

- **WHEN** the first delivery completes
- **THEN** its reservation is released and the second can be prepared

#### Scenario: Restart

- **WHEN** the application restarts with a paused 30 GB delivery holding 10 GB of partial data
- **THEN** the volume keeps a reservation for the remaining bytes and a new delivery cannot claim them

### Requirement: Deliveries per plugin are capped

The host SHALL allow at most four deliveries per plugin in `prepared`, `transferring` or `completing` by default. At the limit it SHALL offer to allow one more delivery now, without changing the cap and with the volume check still applied, or to raise the cap for that plugin. A raised cap SHALL persist per plugin and profile and remain editable in the plugin's settings.

#### Scenario: Default cap reached

- **WHEN** a plugin has four active deliveries and prepares a fifth
- **THEN** the host offers to allow it once or to raise the cap

#### Scenario: Paused deliveries do not count

- **WHEN** a plugin has four paused deliveries and prepares another
- **THEN** the cap does not stop it

#### Scenario: Raised cap persists

- **WHEN** the user raises the cap for a plugin
- **THEN** later deliveries use the new cap until the user changes it

### Requirement: The host's download cache checks free space before a fetch

Before downloading a catalog asset or an extraction tool, the host SHALL require free space on the cache volume for the expected size plus the reserve, or the 1 GiB floor when the size is unknown. The failure SHALL be reported before the transfer starts, with the cache folder and its free space plus a clear-cache action; the cache SHALL NOT ask to continue when free space is unknown.

#### Scenario: Cache volume full

- **WHEN** the cache volume cannot hold the asset plus the reserve
- **THEN** the download does not start and the message names the required and available bytes

#### Scenario: Cache free space unknown

- **WHEN** the cache volume cannot report free space
- **THEN** the download does not start and the user is offered the clear-cache action instead of a continue prompt

### Requirement: Cache and install space are checked together on a shared volume

When the cache and the install target share a volume, the cache requirement and the install's space estimate SHALL be checked together against one free-space reading.

#### Scenario: Shared volume

- **WHEN** the cache and the install target share a volume that fits each requirement alone but not both
- **THEN** the install does not start and the message names the combined requirement

### Requirement: Cache downloads stop at their expected size

A cache download that grows past its expected size SHALL stop and leave nothing in the cache.

#### Scenario: Oversized transfer

- **WHEN** the server sends more bytes than the expected size
- **THEN** the download stops and its part file is removed

### Requirement: First use requires an explicit consent

The first delivery by a plugin SHALL show a consent naming the plugin and its publisher, that the plugin writes the file itself and is not sandboxed, that verification is on by default and can be turned off, and that the origin, license and integrity are the plugin's and the user's responsibility. Declining SHALL abort. The acceptance SHALL be remembered per plugin and profile and shown again after the plugin's grants or the consent text change.

#### Scenario: First delivery

- **WHEN** a plugin delivers a file for the first time in a profile
- **THEN** the consent is shown before the destination dialog

#### Scenario: Decline

- **WHEN** the user declines the consent
- **THEN** nothing is written and a later attempt shows the consent again

#### Scenario: Permission change

- **WHEN** the plugin gains a permission after the consent was accepted
- **THEN** the consent is shown again on its next delivery

### Requirement: Partial deliveries warn before they expire

A delivery in `prepared`, `transferring`, `paused` or `abandoned` SHALL expire seven days after its last activity. The host SHALL warn the user 48 hours before expiry and SHALL NOT delete a partial without confirmation, naming the plugin, the file and the size on disk. While any delivery is near expiry or expired the host SHALL show a warning banner that opens the deliveries screen.

#### Scenario: Near expiry

- **WHEN** a partial reaches 48 hours before its expiry
- **THEN** the banner appears and the deliveries screen lists it with plugin, file, size and time left

#### Scenario: Cleanup requires confirmation

- **WHEN** the user chooses to remove a listed partial
- **THEN** the host confirms and only then deletes the partial

#### Scenario: Expired partial

- **WHEN** a partial passes its expiry without confirmation
- **THEN** it is listed as expired and is not deleted silently

### Requirement: Only orphans are removed without a prompt

Only the partials of an uninstalled plugin and orphans of a cancelled delivery MAY be removed without a prompt, and every such removal SHALL be recorded. A disabled plugin's partials SHALL stay listed.

#### Scenario: Plugin uninstalled

- **WHEN** the plugin that owns a partial is uninstalled
- **THEN** maintenance may remove the partial without a prompt and records the removal

#### Scenario: Plugin disabled

- **WHEN** the plugin that owns a partial is disabled
- **THEN** the partial stays listed as `abandoned` and is not removed

### Requirement: Ports accepts a completed delivery as a guided-setup source

A port install request SHALL accept completed delivery tokens of the calling plugin and profile beside file handles, and SHALL produce the same source review for both. The host SHALL reuse the delivery's SHA-256 for the recipe's accepted hashes when the file's identity is unchanged, and SHALL hash it again otherwise. The recipe's accepted hashes SHALL remain the final gate at every verification level.

#### Scenario: Size-checked delivery and a pinned slot

- **WHEN** a *Size checked* delivery is offered to a slot whose accepted hash differs
- **THEN** the slot refuses it

#### Scenario: Unchanged file

- **WHEN** a verified delivery is offered to a slot and the file has not changed since completion
- **THEN** the host does not read the file again to hash it

### Requirement: The host never executes the delivered file

The host SHALL NOT run the delivered file, open it with an application, or change its permission bits as part of a delivery, at any verification level.

#### Scenario: Executable file

- **WHEN** the delivered file has an executable extension
- **THEN** the host only reports its path and hash and runs nothing
