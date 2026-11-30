# desktop-external-plugins Specification

## Purpose
Manage third-party native plugin packages, publisher identity, execution and updates independently from bundled official providers.

## Requirements

### Requirement: Managed package installation
The application SHALL install third-party plugins only through explicit package import into its managed per-user registry. Packages and publisher-key trust SHALL belong to the OS-user registry; activation and enabled state SHALL belong to the signed-in GameNode account. Packages SHALL be validated before execution. Packages SHALL be installed disabled until the user approves activation for that account, except that one explicitly accepted import SHALL both install the reviewed package and enable its reviewed components for the active profile immediately, with the reviewed permission decisions applied and no application restart required. Arbitrary files dropped outside this flow SHALL NOT be executed as plugins.

#### Scenario: Import a valid package
- **WHEN** a user accepts a valid package review for this platform
- **THEN** its metadata, license and requested permissions were shown before acceptance, no executable ran during validation, and the host installs the package, applies the reviewed permission decisions and enables the compatible components for the active profile in the same running session

#### Scenario: Activation fails after an accepted import
- **WHEN** an accepted package installs but its process cannot be registered or started
- **THEN** the package and its reviewed grants remain installed, the import result reports that the package was installed but not activated with the component error, inventory shows it installed and disabled, and the host does not claim the component is running

#### Scenario: Bundle activates every compatible component
- **WHEN** an accepted bundle review installs a provider and an extension and both are compatible with the host
- **THEN** every component is registered and enabled for the active profile without a restart, a component that is unavailable on this host stays installed inactive, and the bundle inventory reports each component's own installed, enabled and runtime state

#### Scenario: Import review does not trust UI metadata
- **WHEN** the user reviews a selected package archive
- **THEN** the host stages and validates its signed package contents without execution, derives the identity, publisher key, manifest requests and allowed scopes from those verified contents, and requires explicit confirmation of the exact first-use publisher fingerprint before importing it disabled

#### Scenario: Reject an unsafe archive
- **WHEN** an archive contains traversal, absolute paths, links, duplicate or case-colliding entries, excessive expansion or an unsupported architecture
- **THEN** installation is rejected without changing the active version or writing outside staging

### Requirement: Versioned manifest and integrity contract
Packages SHALL declare stable plugin/provider identity, publisher key, SemVer version, API range, target entrypoints, required/optional scoped permissions, optional native access disclosures and bundled license notices. Native access disclosures SHALL be limited to supported OS access names, covered by package integrity, and treated as information rather than sandbox rules. Packages MAY declare optional content platforms and a per-permission impact_if_disabled disclosure; both SHALL be covered by package integrity and remain informational. The import review SHALL show the declared content platforms and permission impacts, allow the user to disable optional permissions before import, and apply those decisions to the active profile without widening any grant. Required permissions SHALL NOT be disabled. The host SHALL verify a publisher signature and hashes covering all payload files and reject unsupported schema versions or unlisted payloads.

#### Scenario: Optional permission is disabled during import
- **WHEN** the user turns off an optional permission in the signed package review before importing
- **THEN** the package is installed, that permission remains denied for the active profile, and the review shows the plugin's impact disclosure for the disabled capability

#### Scenario: Required permission is disabled during import
- **WHEN** an import decision disables a permission the manifest marks required
- **THEN** the host rejects the decision before writing and the package is not imported

#### Scenario: Content platforms are declared
- **WHEN** the manifest declares supported content platforms such as gamecube and wii
- **THEN** the review shows them as informational metadata and they grant no permission, process or execution authority

#### Scenario: Modified executable
- **WHEN** any packaged executable or manifest differs from its signed integrity metadata
- **THEN** installation or launch is refused with an integrity failure

#### Scenario: Missing executable
- **WHEN** the package has no verified entrypoint for the active OS and architecture
- **THEN** the plugin is reported incompatible and no substitute binary is executed

### Requirement: Typed target compatibility declarations
Manifest schema 1 SHALL bind each explicit OS/architecture/ABI target to a verified relative entrypoint and typed optional Windows version/build/product or Linux libc/distribution constraints. These signed fields SHALL NOT use Struct, shell expressions or executable probes. Mandatory requirements SHALL be separate from optional author-tested environments.

#### Scenario: Windows minimum version
- **WHEN** a target requires Windows client build 22000 or later and the detected client build is below that bound
- **THEN** activation is refused with required and detected values, even when OS and architecture match

#### Scenario: Linux libc mismatch
- **WHEN** a target requires glibc and the effective execution environment uses musl
- **THEN** it is incompatible regardless of a matching Linux kernel or CPU architecture

#### Scenario: Explicit distribution support
- **WHEN** a target restricts distributions to Debian version 13 and the detected distribution is outside that allowlist
- **THEN** the host refuses activation rather than inferring support from distribution ancestry

#### Scenario: Test coverage is informational
- **WHEN** all mandatory requirements pass but the author's tested-environment list does not include this distribution release
- **THEN** the target remains eligible and the host identifies the environment as not author-tested

#### Scenario: Constraint conjunction and alternatives
- **WHEN** a target declares multiple mandatory requirements and distribution alternatives
- **THEN** every requirement must pass and at least one distribution alternative must match; an absent distribution allowlist adds no distribution restriction

#### Scenario: Invalid or ambiguous declaration
- **WHEN** selectors are unknown, bounds malformed, ABI contradictory or target selection ambiguous
- **THEN** manifest validation rejects the declaration without deriving a Cartesian product from separate OS and architecture lists

#### Scenario: Distribution version comparison
- **WHEN** a distribution version constraint is evaluated
- **THEN** exact values or documented distribution-specific ordering apply rather than an assumed universal SemVer ordering

### Requirement: Host-owned execution environment detection
Core/platform SHALL detect required OS version/product/build, executable architecture/ABI and Linux distribution/libc facts before candidate code runs, independently of detector plugins. It SHALL evaluate the effective execution environment using background workers for blocking probes. Probes SHALL NOT execute candidate code, package hooks or plugin-supplied detection commands.

#### Scenario: Detection without plugins
- **WHEN** GameNode evaluates its first third-party package with no detector plugin installed
- **THEN** it can assess platform requirements using host-owned detection without executing the candidate

#### Scenario: Isolated Linux execution
- **WHEN** the plugin executes in an isolated environment whose userspace differs from the surrounding host
- **THEN** libc and distribution requirements are evaluated against that execution environment

#### Scenario: Distribution identity and ancestry
- **WHEN** Linux distribution support is evaluated
- **THEN** the detector uses os-release ID/VERSION_ID where available and treats ID_LIKE as diagnostic ancestry rather than automatic allowlist membership

#### Scenario: Missing facts and architecture emulation
- **WHEN** a required fact cannot be established or a target needs architecture emulation
- **THEN** unknown facts remain unknown and emulation requires explicit host policy plus verified execution support instead of being assumed

#### Scenario: Windows product and actual version
- **WHEN** Windows version/build/product requirements are evaluated
- **THEN** reliable platform detection supplies actual values and distinguishes client/server products where required

### Requirement: Compatibility verdict and lifecycle revalidation
The host SHALL return typed compatible/incompatible/indeterminate verdicts with reasons and required/detected values during validation, update selection/activation and before supervised launch with refreshed facts. Activation SHALL require compatible status plus existing integrity/API/grant/consent checks. Failed checks SHALL NOT authorize substitute binaries, shell workarounds or assumed emulation. Compatibility SHALL NOT certify code safety or successful execution.

#### Scenario: Required libc version is unknown
- **WHEN** the host cannot determine a libc version required by the selected target
- **THEN** compatibility is indeterminate and the plugin cannot activate with an actionable detection reason

#### Scenario: Environment changes after installation
- **WHEN** a previously compatible installed target no longer satisfies a mandatory requirement before its next launch
- **THEN** that launch is refused while package state and previous data/history remain available for management

#### Scenario: Verdict precedence
- **WHEN** mandatory constraints contain a known mismatch or unresolved facts
- **THEN** a known mismatch yields incompatible; otherwise unresolved mandatory facts yield indeterminate, and compatible requires all mandatory checks to pass

#### Scenario: Candidate update cannot run
- **WHEN** a candidate update fails compatibility checks
- **THEN** the previous version remains selected and can restart only if it passes current checks; historical data is preserved and no fallback bypass is executed

#### Scenario: Existing import rejection rules
- **WHEN** package validation finds unsupported OS/architecture
- **THEN** existing import rejection rules remain in force rather than permitting execution under an indeterminate verdict

### Requirement: Publisher identity and trust
The host SHALL require explicit initial trust of the publisher key fingerprint and pin it to the installed plugin identity. A signature SHALL NOT imply official status, safe code or legal certification. Publisher-key changes SHALL require separate user re-trust before activation.

#### Scenario: A different key signs an update
- **WHEN** a package with an installed plugin id is signed by an unpinned key
- **THEN** automatic replacement is refused and the current verified version remains active

### Requirement: Independent lifecycle and failure isolation
The user SHALL be able to enable and disable each third-party plugin persistently for the signed-in account and remove its package for the OS user. Third-party plugins SHALL run only while a GameNode account profile is active. Disable SHALL revoke its sessions and stop supervised processes with a bounded grace period. A failed or disabled plugin SHALL NOT erase library history, start new work, or disable official providers.

#### Scenario: Disable a running plugin
- **WHEN** the user disables a plugin during a scan
- **THEN** new API work is refused, supervised execution is stopped and the previous successful library facts remain

#### Scenario: Plugin crashes
- **WHEN** a third-party executable exits unexpectedly
- **THEN** its status reports failure without an unbounded restart loop and official providers continue operating

#### Scenario: Sign-out stops third-party plugins
- **WHEN** the user signs out or the session is rejected
- **THEN** third-party sessions are revoked, supervised processes stop with the bounded grace period and each account's enabled state is retained for its next sign-in

#### Scenario: Remove installed plugin
- **WHEN** the user removes a plugin
- **THEN** its sessions, packages and grants are removed, its store and live rows leave the running library, persisted library history is retained but hidden for a reinstall, and private configuration/secret deletion is a separate choice

### Requirement: Verified consented updates
The host SHALL check a plugin's configured HTTPS update feed using its pinned publisher key, metadata expiry and anti-replay sequence. Periodic checks SHALL be disabled until the user opts in, run no more frequently than once per 24 hours while the app is running, and inspect feed metadata without executing plugin code. The feed SHALL return a bounded JSON envelope containing base64 exact index JSON bytes and a lowercase hexadecimal detached Ed25519 signature over `GameNode/plugin-update-index/v1\0` plus those bytes. A release URL SHALL return the existing ZIP package format (`integrity.json`, `signature.ed25519` and signed payload). The host SHALL verify the index signature, expiry and sequence, then the ZIP size/hash, and extract only payload paths in its signed integrity allowlist using the same bounded path/entry/expanded-size checks as local import. Redirect destinations SHALL pass the same origin, HTTPS and public-address checks at every hop. Updates SHALL require user approval, platform/API compatibility and full package validation. Review SHALL compare permission ids, required status and scopes, native access, license expression/files/notices, publisher identity and API range. Approving package activation SHALL NOT create or widen permission grants. Failed checks, offline feeds, interrupted downloads, invalid archives or failed candidate validation SHALL leave the active version unchanged. New permissions or wider scopes SHALL NOT be granted implicitly.

#### Scenario: Update requests additional access
- **WHEN** an update requests a new permission or wider resource scope
- **THEN** the review shows the old and new permission scopes and required status; approving the package does not grant those requests, which remain denied until separately approved in plugin permissions

#### Scenario: Periodic update checks are opt-in
- **WHEN** the user has not enabled periodic checks or a check is due
- **THEN** the host does not contact update feeds unless opted in; opted-in checks inspect signed metadata at most daily and never execute plugin code

#### Scenario: Review native access, license and API changes
- **WHEN** a candidate package changes native access declarations, license details or API range
- **THEN** the approval review displays the installed and candidate values before activation

#### Scenario: Expired or replayed feed
- **WHEN** update metadata is expired, has an older sequence or has an invalid signature
- **THEN** it is rejected while the installed version remains usable

#### Scenario: Offline update check
- **WHEN** the update feed cannot be reached
- **THEN** the user sees an update-check failure and the active plugin is not disabled solely for that failure

#### Scenario: Update ZIP contains an unlisted or unsafe path
- **WHEN** a downloaded ZIP contains a path not listed by its signed integrity manifest, an unsafe path, or exceeds extraction bounds
- **THEN** extraction and installation fail and the active plugin version remains unchanged

#### Scenario: Update download is interrupted or has the wrong package hash
- **WHEN** a release download ends before its declared size or its SHA-256 differs from the signed index
- **THEN** no package is installed or activated and the active version remains unchanged

#### Scenario: Update redirect widens the approved origin
- **WHEN** an update feed or package URL redirects to an origin that is not currently approved or resolves to a private/local address
- **THEN** the redirected request is refused before contacting that destination and the active version remains unchanged

### Requirement: Atomic activation and rollback
Installation and update SHALL activate only a fully validated version. Interrupted activation SHALL recover deterministically. A failed readiness check SHALL restore the previous verified version with current grants intersected with its own manifest, never older broader grants. Package updates SHALL NOT execute installer hooks.

#### Scenario: Updated process fails readiness
- **WHEN** the candidate process fails activation
- **THEN** the previous verified version is restored with current permission restrictions and an update failure is displayed

#### Scenario: Application stops during activation
- **WHEN** startup detects an incomplete package transaction
- **THEN** it selects a fully verified committed version or leaves the plugin inactive, without executing partially extracted content

### Requirement: License disclosure and bounded compliance checks
Each package SHALL provide an SPDX expression or a documented custom LicenseRef, local license texts and applicable third-party notices. The host SHALL reject missing or malformed required license metadata, display notices offline and allow proprietary third-party licenses at the public process/API boundary without claiming automatic legal compliance certification.

#### Scenario: Proprietary plugin with notices
- **WHEN** an otherwise valid independently distributed plugin declares a proprietary LicenseRef with included terms
- **THEN** its terms can be reviewed offline and it is not rejected solely because the Core uses GPL

#### Scenario: License file absent
- **WHEN** a manifest references a missing license or notice file
- **THEN** package validation fails with an actionable license-metadata error

### Requirement: Provider and extension package kinds
A managed package SHALL declare whether it owns a provider or acts as an extension without one. Extensions SHALL use their own plugin identity and approved resource contexts. They SHALL be able to contribute custom launch recipes without creating a store, reusing an official provider id or altering official package metadata.

#### Scenario: Install a launch-only extension
- **WHEN** a valid package declares extension kind and requests game.custom_launch
- **THEN** it can be reviewed, installed and enabled without a provider manifest and remains subject to normal identity, permission and signature checks; when the host cannot compose a verified extension process runtime, inventory explains that the runtime is unavailable and offers no activation control

#### Scenario: Activate an extension after an accepted import
- **WHEN** an accepted import installs an extension whose negotiated runtime is supported and whose reviewed permissions are decided
- **THEN** the host registers the verified extension slot and enables it for the active account in the same session, and later starts it under the supervised lifecycle using its authenticated plugin identity and user-selected target-game context, with no provider identity or provider-owned service context

### Requirement: Attributed persistence budgets
The host SHALL account managed persistent data by owning plugin, dataset/category, logical/physical usage, quota, last use and retention. Plugin callers SHALL receive only their own logical accounting. Exact local paths and global accounting SHALL be visible only through host-owned user administration.

#### Scenario: Performance history consumes quota
- **WHEN** a plugin persists performance samples until its approved quota is reached
- **THEN** additional writes report resource exhaustion or follow the approved retention policy without deleting another plugin data

### Requirement: Uninstall offers persistence retention
Uninstall SHALL offer keeping or deleting the plugin managed persisted data, showing the user its size, location and consumer dependencies. Kept data SHALL remain inert and attributed to its original producer/version. Reinstall or future consumers SHALL require normal authorization; uninstall SHALL not delete games, saves or archives.

#### Scenario: Keep for future reuse
- **WHEN** the user uninstalls a plugin and chooses to retain its data
- **THEN** executable code and grants are removed while archived data remains available only through newly authorized API access

### Requirement: User-controlled cross-plugin cleanup
Host administration SHALL offer reviewed cleanup of unused/uninstalled or large plugin datasets with size/path/dependency previews and protection controls. Global automatic cleanup SHALL default off. Plugin-initiated cleanup SHALL remain limited to its own namespace regardless of user game-file grants.

#### Scenario: Reclaim unused data
- **WHEN** the user selects an uninstalled plugin dataset in cleanup
- **THEN** only the reviewed managed data is deleted and actual reclaimed space or failure is reported

### Requirement: Packaged extension schema assets
A package declaring public metadata/custom-data schemas SHALL include versioned declarative schema assets covered by integrity metadata. Namespace ownership and sensitive field classifications SHALL be validated. Schema assets SHALL not introduce executable hooks, remote code or unknown security-relevant manifest fields.

#### Scenario: Unsafe external schema reference
- **WHEN** a package schema attempts to load an external reference during validation
- **THEN** validation refuses it without network retrieval or executing plugin code

### Requirement: Manifest playtime capability declarations
The manifest SHALL declare whether the plugin can identify playtime and pauses, and whether accounting without pause detection is disabled or uses application-open time. These declarations SHALL be covered by package integrity checks and exposed before activation. A declaration SHALL NOT itself grant reporting permission.

#### Scenario: Capability changes on update
- **WHEN** an update changes pause detection or the accounting mode
- **THEN** the host presents the changed policy and any application-open warning before activation and preserves the user's disabled-accounting preference

### Requirement: Plugin game actions require host-issued user intent
The host MUST bind plugin launch and installation requests to a valid, short-lived user intent or an explicit confirmation, and MUST reject stale, reused, foreign or target-revision-mismatched intents.

#### Scenario: Missing intent waits for confirmation
- **WHEN** a plugin requests launch or installation without a valid intent
- **THEN** the host does not perform the action and exposes an explicit confirmation job

#### Scenario: Core starts an extension for a selected game
- **WHEN** the user selects **Start with extension** for a game and chooses an installed, trusted, enabled extension and Play or Install
- **THEN** Core resolves the installation and target, starts a supervised one-shot `Extension` session scoped to that game, and passes a single-use intent bound to the plugin, publisher, active profile epoch, installation, operation and current target revision as `GAMENODE_PLUGIN_USER_INTENT_ID`

#### Scenario: Extension action is restricted to the Core-selected target
- **WHEN** an extension spends the startup intent with a different plugin, publisher, profile, game, installation, operation or target revision
- **THEN** the intent is rejected and the host follows the explicit-confirmation flow; the extension cannot substitute a target supplied in its own session request

#### Scenario: No eligible extension is available
- **WHEN** the selected game has no installed, trusted and enabled extension with the requested action grant
- **THEN** Core does not start an extension process or issue an intent

### Requirement: Filesystem scope is approved by the host
The host MUST collect explicit user approval for a plugin's selected folder and operations, persist only the approved scope, and fence access when approval is revoked.

#### Scenario: Scope is revoked during use
- **WHEN** a user revokes a folder approval
- **THEN** new access is denied and existing handles or queued operations are fenced

### Requirement: Plugin configuration remains isolated
The host MUST route Configure to an isolated plugin-owned window or an explicitly authorized closed-schema settings form, scoped to the active plugin and account profile.

#### Scenario: Account profile changes
- **WHEN** the active account changes while a plugin window is open
- **THEN** the old window context is fenced before another profile is exposed

#### Scenario: An install intent enters host review
- **WHEN** a plugin presents a valid user intent for installation
- **THEN** the host starts the install workflow but does not install until the Core preview, validations and explicit user confirmation complete

### Requirement: Enable and disable apply live

Enabling a third-party provider SHALL start its supervised process and request a library scan in the running desktop. Disabling it SHALL stop the process with the bounded grace period, publish the stopped availability and keep previously successful library facts visible. Neither operation SHALL require an application restart.

#### Scenario: Enable without a restart

- **WHEN** the user enables a compatible provider
- **THEN** its process starts and a scan populates its games in the running library

#### Scenario: Disable keeps cached games

- **WHEN** the user disables an active provider
- **THEN** its process stops, its cached rows stay visible, and enabling it again starts the process and scans without a restart

### Requirement: Updates and rollbacks apply live

An approved update or rollback SHALL replace the supervised configuration of a third-party plugin, restart its process and request a library scan in the same session. A restart SHALL only be required to recover from a crash, never to complete a lifecycle operation.

#### Scenario: Update and rollback stay live

- **WHEN** an approved update or rollback changes the active provider version
- **THEN** the supervised configuration is replaced and a scan reflects the new discovery records in the same session

### Requirement: Uninstall and reinstall update the live library

Uninstalling a provider SHALL remove it and its live rows from the running library immediately, unregister it and drop its immutable process slot; persisted rows SHALL remain hidden while the provider is not loaded. A late discovery answer for a removed provider SHALL be ignored. Reinstalling SHALL register the provider, add it back to the library and scan it in the same session.

#### Scenario: Uninstall a provider while the library is open

- **WHEN** the user uninstalls an active provider
- **THEN** its store shortcut and live rows leave the running library, its process slot and registration are removed, and its persisted rows stay hidden until a reinstall

#### Scenario: Reinstall in the same session

- **WHEN** the user imports the provider again without restarting
- **THEN** it is registered and enabled, its store and rows return, and a new scan repopulates the records

#### Scenario: Late answer after uninstall

- **WHEN** a discovery answer arrives for a provider removed during the scan
- **THEN** the answer is ignored and does not recreate its rows

### Requirement: Upgrade compatibility with existing installations
The application SHALL open the data created by every previously shipped version without loss or manual repair. A shipped schema migration SHALL keep its version, name and content, and new migrations SHALL be numbered after the latest shipped version. The host SHALL verify the recorded migration history before applying migrations and SHALL leave a mismatched, foreign or newer database unchanged. It SHALL preserve a verified snapshot before migrating a database that holds user data.

#### Scenario: Update an installation created by the shipped lineage
- **WHEN** the application starts on a database created by a shipped build with user data in every migrated table
- **THEN** every migration of this program that the database lacks is applied in order, the complete current schema exists, and no existing row is lost or changed

#### Scenario: Migration history does not match
- **WHEN** a recorded migration name differs from the migration list for the same version, or the file is not a GameNode database
- **THEN** the application refuses to migrate, reports the reason and leaves the database file byte-for-byte unchanged

#### Scenario: A migration fails
- **WHEN** a pending migration fails while upgrading a database with user data
- **THEN** that migration is rolled back, earlier migrations stay committed, a snapshot taken before the upgrade remains available and the failure is reported without data loss

#### Scenario: An older application opens an upgraded database
- **WHEN** a previous build opens a database whose recorded version is newer than it supports
- **THEN** it refuses to open it, leaves it unmodified and a later start of the newer build upgrades nothing it has already applied

### Requirement: Development-only plugin state is never reinterpreted
State that existed only in development builds of this program SHALL either be carried over idempotently or be refused without modification. A carried-over publisher pin SHALL NOT replace a different pin or make a publisher trusted by itself, and carried-over grants SHALL NOT exceed what the current manifest and review allow. Original files SHALL be retained.

#### Scenario: A development-only publisher pin conflicts with the trust store
- **WHEN** a legacy publisher pin names a plugin whose current trust-store pin has a different key
- **THEN** the current pin is kept, the legacy key is not trusted, the publisher appears as a changed key that needs separate re-trust, and the legacy file is retained
