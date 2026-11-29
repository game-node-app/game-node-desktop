# Spec Delta

## Purpose

Define the contract a plugin uses to hand GameNode a file the user already owns: where it goes, how
much of it was verified, how it survives a restart, how much space it is granted, and when a
partial is cleaned up. The host delivers a file; it never installs, executes or endorses what a
plugin brings.

## ADDED Requirements

### Requirement: A delivery places one user-sourced file

A delivery SHALL produce exactly one file in a folder the user chose. The host SHALL NOT extract, install, register, execute, or set an executable bit on the delivered file. The result SHALL be its path, size and SHA-256 when verification ran. Multiple files SHALL require multiple deliveries.

#### Scenario: Single file

- **WHEN** a plugin delivers one file
- **THEN** the result names that file's path and size and nothing else changed on disk

#### Scenario: Installer file

- **WHEN** the delivered file is an installer
- **THEN** the host does not run it or mark it executable

### Requirement: The user chooses the destination

The destination folder SHALL come from the user through a host dialog. A plugin SHALL NOT name, choose or create the destination folder; the host MAY open the dialog at the folder used last. The delivered file's name SHALL be a single path component without separators.

#### Scenario: Plugin proposes a path

- **WHEN** a plugin asks for a delivery into a folder of its own choosing
- **THEN** the host refuses and asks the user for a folder instead

#### Scenario: Nested name

- **WHEN** the plugin sends a file name containing a separator or `..`
- **THEN** the delivery is refused before any write

### Requirement: The partial lives where the user wants it

The partial file SHALL live by default in a hidden folder inside the destination. The user SHALL be able to choose another scratch folder, on the same volume or another one, when a different disk has more space or is faster. A scratch folder on another volume SHALL make the host copy the verified partial to the destination and rename it there, and both volumes SHALL satisfy the space requirement.

#### Scenario: Default scratch folder

- **WHEN** the user prepares a delivery without changing the scratch folder
- **THEN** the partial is written under a hidden folder inside the destination

#### Scenario: Scratch folder on another volume

- **WHEN** the user chooses a scratch folder on a faster disk
- **THEN** the delivery writes there, and completing it copies the verified file to the destination before renaming it

#### Scenario: Destination removed

- **WHEN** the destination folder is deleted while the partial exists elsewhere
- **THEN** the delivery fails at completion and the partial is kept

### Requirement: Verification runs by default and can be turned off

The host SHALL verify a delivered file by default, comparing a hash the plugin computed at the source with the host's own hash computed at the destination. The user SHALL be able to turn verification off for a delivery; the host then skips hashing and reports that verification was disabled and which level it could still check.

#### Scenario: Verification on

- **WHEN** the user keeps verification enabled and the plugin declares a source hash that matches
- **THEN** the result reports *Verified* with that hash

#### Scenario: Verification off

- **WHEN** the user disables verification for a delivery
- **THEN** the host does not hash the file and the result says verification was disabled

#### Scenario: Size only

- **WHEN** verification is on, no hash is declared and the declared size matches
- **THEN** the result reports *Size checked* with the hash the host computed

### Requirement: The verification level is declared and never overstated

The host SHALL report *Verified* only when a declared hash matches the computed one, *Size checked* when only a declared size matches, and *Unverified* when nothing was compared. A plugin-declared hash SHALL be treated as a claim, never as proof, and a mismatch SHALL fail the delivery.

#### Scenario: Hash mismatch

- **WHEN** the declared hash does not match the delivered file
- **THEN** the delivery fails, the file is not promoted and the partial is kept

#### Scenario: Nothing declared

- **WHEN** the plugin declares neither hash nor size and verification runs
- **THEN** the result reports *Unverified* with the hash the host computed

### Requirement: A delivery can be resumed

A prepared delivery SHALL persist its token, destination, scratch folder and partial path. After a restart the plugin SHALL be able to continue the same delivery. A partial file SHALL never be offered as a delivered source. Cancelling SHALL keep or discard the partial as requested.

#### Scenario: Restart mid-transfer

- **WHEN** the application restarts while a delivery is in progress
- **THEN** the delivery is listed as resumable and continuing writes to the same partial path

#### Scenario: Cancel and keep

- **WHEN** the user cancels a delivery and chooses to keep the partial
- **THEN** the partial remains available to resume and is not offered as a source

### Requirement: Free space is checked before a delivery starts

Before granting a token the host SHALL require free space for the declared size plus a reserve of the larger of 512 MiB and five percent, capped at 2 GiB. An undeclared size SHALL require at least 1 GiB. When the operating system cannot report free space the host SHALL ask the user whether to continue anyway.

#### Scenario: Enough space

- **WHEN** the destination has the declared size plus the reserve free
- **THEN** the delivery is prepared

#### Scenario: Not enough at prepare

- **WHEN** the destination has less free space than required
- **THEN** the delivery is refused before any file is written, naming the required and available bytes

#### Scenario: Unknown free space accepted

- **WHEN** the destination volume cannot report free space and the user confirms continuing
- **THEN** the delivery is prepared and the partial is tracked normally

#### Scenario: Unknown free space declined

- **WHEN** the destination volume cannot report free space and the user declines
- **THEN** nothing is written and the delivery is refused

### Requirement: Free space is checked again before promotion

Before promoting a partial to its final name the host SHALL recheck free space on the destination volume, and on the scratch volume when they differ. A failure SHALL leave the partial intact so the delivery can be completed after the user frees space.

#### Scenario: Space lost during a long transfer

- **WHEN** the destination no longer has room when the plugin completes the delivery
- **THEN** the file is not promoted, the partial is kept and the error names the required and available bytes

#### Scenario: Retry after freeing space

- **WHEN** the user frees space and the plugin completes the same delivery again
- **THEN** the partial is promoted without transferring it again

### Requirement: Concurrent deliveries reserve space on their volume

Deliveries in progress on the same volume SHALL reserve their declared size plus the reserve — the 1 GiB minimum when no size was declared — and a new delivery SHALL be refused when the remaining free space cannot satisfy both. A reservation SHALL be released when the delivery completes, is cancelled, or expires.

#### Scenario: Two large deliveries

- **WHEN** two deliveries that together exceed the free space are prepared on one volume
- **THEN** the second is refused while the first is still in progress

#### Scenario: Release after completion

- **WHEN** the first delivery completes
- **THEN** its reservation is released and the second can be prepared

### Requirement: Deliveries per plugin are capped

The host SHALL allow at most four concurrent deliveries per plugin by default. At the limit it SHALL offer to allow one more delivery now, or to raise the cap for that plugin. A raised cap SHALL persist and remain editable in the plugin's settings.

#### Scenario: Default cap reached

- **WHEN** a plugin has four deliveries in progress and prepares a fifth
- **THEN** the host offers to allow it once or to raise the cap

#### Scenario: Raised cap persists

- **WHEN** the user raises the cap for a plugin
- **THEN** later deliveries use the new cap until the user changes it

### Requirement: The download cache checks free space before a fetch

Before downloading a catalog asset or an extraction tool, the host SHALL require free space on the cache volume for the file plus the reserve. The failure SHALL be reported before the transfer starts, with the cache size and a clear-cache action; the cache SHALL NOT ask to continue when free space is unknown.

#### Scenario: Cache volume full

- **WHEN** the cache volume cannot hold the asset plus the reserve
- **THEN** the download does not start and the message names the required and available bytes

#### Scenario: Cache free space unknown

- **WHEN** the cache volume cannot report free space
- **THEN** the download does not start and the user is offered the clear-cache action instead of a continue prompt

### Requirement: First use requires an explicit consent

The first delivery by a plugin SHALL show a consent naming the plugin and its publisher, the verification expected for that delivery, and that the origin, license and integrity are the plugin's and the user's responsibility. Declining SHALL abort. The acceptance SHALL be remembered per plugin and profile and shown again after the plugin's permissions change.

#### Scenario: First delivery

- **WHEN** a plugin delivers a file for the first time in a profile
- **THEN** the consent is shown before the destination dialog

#### Scenario: Decline

- **WHEN** the user declines the consent
- **THEN** nothing is written and the plugin cannot retry without showing the consent again

#### Scenario: Permission change

- **WHEN** the plugin gains a permission after the consent was accepted
- **THEN** the consent is shown again on its next delivery

### Requirement: Partial deliveries warn before they expire

The host SHALL warn the user 48 hours before a partial expires and SHALL NOT delete it without confirmation, naming the plugin, the file and the size on disk. While any partial is near expiry or expired the host SHALL show a warning banner; opening it SHALL list the partials with their plugin, file, size and remaining time.

#### Scenario: Near expiry

- **WHEN** a partial reaches 48 hours before its expiry
- **THEN** the banner appears and the dialog lists it with plugin, file, size and time left

#### Scenario: Cleanup requires confirmation

- **WHEN** the user chooses to remove a listed partial
- **THEN** the host confirms and only then deletes the partial

#### Scenario: Expired partial

- **WHEN** a partial passes its expiry without confirmation
- **THEN** it is listed as expired and is not deleted silently

### Requirement: The host never executes the delivered file

The host SHALL NOT run the delivered file, open it with an application, or change its permission bits as part of a delivery, at any verification level.

#### Scenario: Executable file

- **WHEN** the delivered file has an executable extension
- **THEN** the host only reports its path and hash and runs nothing
