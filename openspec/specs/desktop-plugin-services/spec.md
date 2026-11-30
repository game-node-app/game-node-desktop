# desktop-plugin-services Specification

## Purpose

Expose explicit provider-scoped host services that let the Steam plugin own its integration while GameNode retains application authority, protected persistence and platform resource ownership.

## Requirements

### Requirement: Host services require explicit grants
Each host service SHALL require its named grant and validate plugin, session, operation, the applicable provider or runtime-content context and applicable profile/account generation. A denied call SHALL return no protected data and apply no side effect. Private resources of another plugin SHALL remain inaccessible. Explicit public-pool category or selected-record operation grants SHALL authorize only eligible shared resources, never foreign credentials or private namespaces. A selected-record read does not require a category-wide grant; query selectors identify only the authorized categories or records. Public domain deletion is governed by its explicit record/category delete grant and remains distinct from storage.persist cleanup, which addresses only the caller's own private namespace.

#### Scenario: Missing permission
- **WHEN** a session without secret or login grants requests those services
- **THEN** the host rejects it without reading credentials or opening a window

#### Scenario: Cross-plugin handle
- **WHEN** a plugin presents another plugin's resource handle
- **THEN** access is rejected unless an explicit shared-resource operation grant covers that handle; matching permission names alone do not authorize access

#### Scenario: Selected shared record access
- **WHEN** a plugin queries one explicitly authorized published record without a category-wide grant
- **THEN** the host returns only that record and applies the same restriction through domain and Data APIs

#### Scenario: Public deletion and private cleanup remain separate
- **WHEN** a plugin deletes an explicitly authorized published domain record while cleaning persistent data
- **THEN** the domain delete grant applies to that record and storage.persist cleanup remains confined to the caller's own private namespace

### Requirement: Provider context excludes application secrets
`provider.context.read` SHALL expose only validated configuration, platform, negotiated limits and operation context belonging to the caller's provider. It SHALL exclude GameNode tokens, unrelated provider configuration, raw database access and internal commands.

#### Scenario: Steam initializes
- **WHEN** Steam requests its authorized initialization context
- **THEN** it receives its own provider configuration and public operational limits without GameNode credentials

### Requirement: Discovery permission submits installed observations
`library.discovery` SHALL accept installed-game observations only for the current authenticated provider operation or a host-issued scoped runtime-content operation. Success with no games SHALL be distinct from failure. Validated observations SHALL enter existing reconciliation rather than granting direct library mutation. Runtime-content contexts SHALL bind plugin identity and approved roots without provider impersonation or authority over foreign provider facts.

#### Scenario: Steam is absent
- **WHEN** discovery succeeds without finding a Steam installation
- **THEN** the host applies a successful empty installed result

#### Scenario: Discovery fails
- **WHEN** the plugin reports a scan-level failure
- **THEN** the previous installed facts remain and a categorized error is shown

#### Scenario: Extension discovers runtime content
- **WHEN** an authorized extension without a provider submits content observations under a current host-issued runtime-content operation and approved roots
- **THEN** Core reconciles content and candidate runtime bindings without granting a provider account context or executing content

#### Scenario: Discovery context missing
- **WHEN** discovery is submitted without either a valid provider operation or a valid scoped runtime-content operation
- **THEN** the host rejects it without modifying successful discovery facts

### Requirement: Catalog permission represents account ownership
`library.catalog` SHALL accept complete owned and Family fact sets for the authorized account operation. Each category SHALL distinguish complete, empty, failed and unchanged results. Partial or stale results SHALL NOT replace successful facts. This grant SHALL NOT authorize a browsable PC ports catalog or installation work.

#### Scenario: Family fails independently
- **WHEN** owned results succeed and Family results fail
- **THEN** owned facts update while applicable previous Family facts remain with a separate warning

#### Scenario: Valid category is empty
- **WHEN** the current account successfully completes a category with no games
- **THEN** its previous facts for that category are cleared

#### Scenario: Plugin requests port installation
- **WHEN** a plugin with only `library.catalog` requests installation of a release asset
- **THEN** that request is not authorized by the ownership grant

### Requirement: Account services exchange non-secret state
`account.state.read` SHALL expose the caller's saved non-secret account metadata. `account.state.publish` SHALL accept typed identity, connection state, timestamps and categorized failures for authorized transitions. Secrets SHALL NOT enter GUI state, and persistence indicators SHALL reflect actual service outcomes.

#### Scenario: Restore saved account
- **WHEN** the plugin reads its identity and validates its saved session
- **THEN** it can publish connected state for the generic account controls

#### Scenario: Credential persistence fails
- **WHEN** login succeeds but the secret cannot be saved
- **THEN** the GUI reports session-only connection without claiming successful persistence

### Requirement: Account transitions reject obsolete side effects
Cancel, sign-out, account replacement and profile changes SHALL invalidate obsolete operations. Authorization SHALL be rechecked before committing queued writes or results. A verified identity replacement SHALL clear old owned/Family facts before new ownership can be applied.

#### Scenario: Late login after sign-out
- **WHEN** an invalidated login attempts to save its credential or publish success
- **THEN** neither operation restores the old account

#### Scenario: New account cannot load its catalog
- **WHEN** a verified different identity replaces the old account and catalog retrieval fails
- **THEN** old ownership stays cleared while installed games, matches, covers and history remain

### Requirement: Login windows are isolated and scoped
`auth.webview` SHALL authorize opening, focusing, cancelling and closing a bounded login attempt. The host SHALL enforce approved HTTPS navigation, an ephemeral profile and no frontend command access from remote content. Cancelling, closing or timing out SHALL preserve the previous account without saving an unsuccessful attempt.

#### Scenario: Steam Guard
- **WHEN** the user completes Steam login including an applicable Guard challenge
- **THEN** the isolated window supports the approved flow and the plugin validates the resulting session

#### Scenario: User closes during extraction
- **WHEN** the user closes the login window while cookie collection or page extraction is pending
- **THEN** the desktop remains alive, the attempt ends without a late successful login and temporary resources are cleaned up

#### Scenario: External link
- **WHEN** the login flow targets an external approved HTTPS link
- **THEN** it follows the declared browser policy without granting that page application access

### Requirement: Login extraction follows approved policy
`auth.webview.cookies.read` SHALL return only approved cookies from the caller's active attempt. `auth.webview.page.read` SHALL return only the approved bounded probe on its exact allowed origin. Secret-bearing responses SHALL remain outside logs, errors, snapshots and React state.

#### Scenario: Authenticated page supplies session context
- **WHEN** the approved cookie collection and page probe establish a Steam session
- **THEN** the plugin receives the identity and temporary token needed to validate it

#### Scenario: Undeclared origin or probe
- **WHEN** a request exceeds the trusted origin, cookie or probe policy
- **THEN** the host rejects it without executing arbitrary extraction

### Requirement: Secret permissions protect provider-owned credentials
`secrets.read`, `secrets.write` and `secrets.delete` SHALL be independently authorized for the caller's logical namespace. Windows SHALL use Credential Manager without a plaintext fallback. Linux SHALL retain Secret Service or its existing private-file fallback. Replies SHALL distinguish absence, success, locked/unavailable storage and failure.

#### Scenario: Linux fallback is used
- **WHEN** Secret Service is absent and the existing fallback stores a Steam credential
- **THEN** the file is private to the OS user and the GUI identifies unencrypted storage

#### Scenario: Windows storage fails
- **WHEN** Credential Manager cannot save a credential
- **THEN** failure is reported without writing a plaintext replacement

#### Scenario: Sign-out deletion fails
- **WHEN** the authoritative credential cannot be deleted
- **THEN** sign-out reports failure and preserves existing mainline account behavior

### Requirement: Existing Steam credentials remain authoritative
Upgrading SHALL preserve access to existing valid Steam credentials and account metadata without forcing login. Successful sign-out SHALL remove the authoritative credential, and legacy restore paths SHALL NOT resurrect it. Profile isolation used for validation SHALL NOT modify the user's live credentials.

#### Scenario: Mainline profile upgrades
- **WHEN** an existing profile with a valid Steam credential opens in the integrated application
- **THEN** the plugin restores it through the host and keeps its stable library identities

#### Scenario: Restart after sign-out
- **WHEN** the application restarts after successful sign-out
- **THEN** no legacy credential alias silently reconnects the account

### Requirement: Counter permission reports observations
`playtime.counter` SHALL accept validated provider-local totals and last-played observations. Core SHALL retain tracking, Store/Internal selection, GameNode attribution, deduplication and submission policy. Missing values SHALL leave prior totals unchanged and SHALL NOT introduce new measured-session submission behavior.

#### Scenario: Windows gameplay exits
- **WHEN** Core observes a Steam game exit with Store selected
- **THEN** it requests plugin counter observations and applies existing submission rules

#### Scenario: Preference changes during a request
- **WHEN** the user switches to Internal or changes GameNode account before completion
- **THEN** the old observation cannot submit totals under obsolete context

### Requirement: Action declarations remain host-validated
`provider.actions.declare` SHALL accept Play/Install declarations only within the trusted descriptor's schemes and templates. The host SHALL validate and execute the filled target without a shell. The grant SHALL NOT authorize arbitrary executables, filesystem installation or GameNode REST calls.

#### Scenario: Catalog-only Steam entry
- **WHEN** the user invokes the supported action for an owned or shared uninstalled game
- **THEN** the host uses the approved Steam URI declaration and existing launcher behavior

#### Scenario: Declaration widens authority
- **WHEN** a plugin declares a target outside its approved schemes and templates
- **THEN** the host rejects it without launching anything

### Requirement: Steam outputs do not grant GameNode authority
Plugins SHALL return public observations while Core/Engine retains GameNode authentication, reconciliation, matching, favorites, covers, tracking, persistence and synchronization. The API SHALL expose no GameNode credential, raw REST access or unrelated library mutation.

#### Scenario: Owned games arrive
- **WHEN** authorized Steam ownership results complete
- **THEN** Core reconciles them while preserving stable IDs and saved user metadata

#### Scenario: GameNode account changes
- **WHEN** provider results arrive for obsolete application-account context
- **THEN** they cannot apply or submit data under that obsolete context

### Requirement: Native process access is described accurately
Trusted metadata SHALL declare Steam's native file, HTTPS and Windows registry access separately from host-enforced service grants. A same-user native process SHALL NOT be presented as sandboxed, and API authorization SHALL remain required for host-owned resources.

#### Scenario: Steam reads its own configuration
- **WHEN** the plugin reads local Steam files or contacts Steam directly
- **THEN** documentation identifies native process access rather than claiming a host-enforced file or network sandbox

### Requirement: Shared plugin data is private until explicitly granted
The host MUST keep published datasets private by default and persist common-category and selected-record read grants for the host-authenticated plugin, publisher and profile. Every common-data query MUST explicitly select its category or record, and the same current grants MUST filter all query, projection and subscription paths. Durable records SHALL be filtered by the current grants on every read, including reads that happen while the producer is offline.

#### Scenario: A query omits an authorized category selector
- **WHEN** a consumer reads shared data without selecting an authorized category or record scope
- **THEN** the host excludes that data from the result

#### Scenario: An activation grant survives restart without triggering a read
- **WHEN** a user selects a common-data category for a plugin and the host later restarts
- **THEN** the grant remains associated only with that plugin's authenticated publisher/profile identity, but the plugin sees common records only when a later query explicitly selects the category

#### Scenario: Data list resumes as a watch without a gap
- **WHEN** a consumer starts `DataWatch` using the snapshot revision returned by `DataList`
- **THEN** the host starts the bounded subscription after that exact revision or rejects a stale cursor, without silently skipping intervening records

#### Scenario: Durable record read while the producer is stopped
- **WHEN** a consumer with the applicable grant reads a durable published record and the producer plugin is not running
- **THEN** the record is returned under the same field projection and revision rules as a session record

### Requirement: Published data preserves host provenance
The host MUST assign source, publisher, package/version and record identity and MUST reject plugin-supplied authority or ownership fields. Durable records SHALL keep the assigned provenance and owner identity across restarts and producer sessions.

#### Scenario: Producer forges another owner
- **WHEN** a plugin submits a record with a foreign owner identity
- **THEN** the host rejects or replaces the forged attribution using authenticated identity

#### Scenario: Provenance survives a restart
- **WHEN** the host restarts and a durable record is read again
- **THEN** its producer identity, package version, origin and schema remain the host-assigned values from publication

### Requirement: Managed persistence is owner-scoped and bounded
The host MUST expose durable plugin data only through logical owner-scoped APIs with explicit retention, quotas and cleanup rules.

#### Scenario: Cleanup targets a foreign namespace
- **WHEN** a plugin requests deletion by a foreign namespace selector
- **THEN** the host rejects the operation without disclosing physical paths or foreign records

#### Scenario: Archived data is considered after uninstall
- **WHEN** an installation or a new consumer requests access to data archived after uninstall
- **THEN** the host requires a separate review for reuse and does not grant the new consumer implicit access

### Requirement: Downgrades and publisher changes require explicit review
The host MUST reject downgrade selections from automated update feeds. A user-requested downgrade MUST use the normal verified-package path, present the source and target versions with a warning, and require explicit confirmation before activation. A publisher-key change MUST have a separate re-trust review bound to the exact new fingerprint.

#### Scenario: An update feed advertises a lower version
- **WHEN** an automated feed offers a release below the active plugin version
- **THEN** the host does not activate it or silently change the active package

#### Scenario: The user requests a downgrade
- **WHEN** the user selects a verified lower version for downgrade
- **THEN** the host shows the active and target versions and requires explicit confirmation before changing the active package

#### Scenario: The package changes publisher key
- **WHEN** an update package is signed by a key different from the pinned publisher key
- **THEN** the host requires a separate confirmation of the exact new fingerprint before activation

### Requirement: Private plugin data remains recoverable across package rollback
The host MUST keep the authenticated plugin/publisher/profile owner namespace stable across package versions. Plugins MUST use versioned logical keys or schema identifiers when private data changes shape. The host MUST NOT automatically destroy older schema versions during update or downgrade, and rollback MUST retain current grants intersected with the selected package's manifest. Archived data reuse after uninstall remains subject to a separate host review and does not authorize a new consumer.

#### Scenario: A plugin writes a new private-data schema
- **WHEN** a plugin version changes the shape of private data
- **THEN** the new data uses a versioned logical key or schema identifier and older values remain available for a compatible rollback

#### Scenario: A package is rolled back
- **WHEN** the host restores the last-known-good package after failed activation or an explicitly confirmed downgrade
- **THEN** the owner namespace remains stable, older compatible values are retained, and permissions are limited to the current grants intersected with that package's manifest

### Requirement: Durable shared records are owner-scoped and bounded
Durable shared records SHALL live in a host-owned store with per-owner quotas, TTL, retention and cleanup. A publisher SHALL replace only its own record for the same dataset/resource, and uninstall SHALL offer keep-or-delete for its durable records.

#### Scenario: Quota or retention prunes records
- **WHEN** a producer's durable records exceed its age or byte limit
- **THEN** the host prunes the oldest unprotected records and reports the reclaimed space without touching another owner

#### Scenario: Another producer's record is protected
- **WHEN** a producer publishes a record for a resource already published by another plugin
- **THEN** only its own record is replaced and the other producer's record remains unchanged

#### Scenario: Producer uninstalled
- **WHEN** the producer is uninstalled and the user chooses to keep its durable data
- **THEN** the records remain inert under the original owner and a future consumer requires the normal reviewed access

#### Scenario: No session-only persistence
- **WHEN** a producer publishes SESSION_ONLY data
- **THEN** the record is not written to the durable store and disappears with the producer session

### Requirement: Game performance batches and history are bounded and explicitly attributed
The host MUST accept bounded FPS/CPU/RAM batches from the authenticated producer and bind series to the selected game/installation and host computer/session. Samples MUST identify source, units, windows and FPS/CPU/memory semantics. Preserve gaps, reject invalid sequences/values, enforce quotas with explicit backpressure, retain only for the producer session, and query retained samples under current sharing authorization without interpolation or prediction.

#### Scenario: A plugin reports a measured series for its selected game
- **WHEN** a plugin with `game.performance.publish` submits valid FPS, CPU and RAM samples matching its host-selected game/installation
- **THEN** the host stores the bounded series with its source, units, sampling semantics, runtime context, host identity, provenance and sequence coverage

#### Scenario: Missing or out-of-order samples arrive
- **WHEN** sequence values contain a gap or a batch duplicates/regresses a previously accepted sequence
- **THEN** the host reports retained coverage and dropped counts for the gap and rejects the duplicate/regressed batch without fabricating zero values

#### Scenario: A batch exceeds a rate or retention bound
- **WHEN** a producer exceeds the batch interval or a batch/series would exceed its byte/sample quota
- **THEN** the host returns an explicit backpressure outcome with retry and dropped-sample information and preserves the previously accepted series

#### Scenario: A consumer queries a shared performance series
- **WHEN** a consumer has `game.performance.read` and explicitly selects the common performance-history category or an authorized record
- **THEN** List/Get/Watch/QuerySeries/Aggregate return only records allowed by the current sharing policy, with units, source and coverage; omitted selectors leave foreign common records private

#### Scenario: Aggregate uses only available observations
- **WHEN** a consumer requests average, min, max or a percentile over an authorized time interval
- **THEN** the host computes from retained samples and reports units, count, provenance and gaps without interpolation or prediction

### Requirement: Typed resource extensions remain bounded and optional
The host MUST validate extension envelopes as a bounded set and resolve schemas from integrity-verified package assets bound to the authenticated plugin and publisher. Extensions MUST NOT replace typed authority fields. Unknown optional schemas MUST leave the typed base usable; only schema-validated fields may be projected under current policy.

#### Scenario: Reader encounters an unsupported optional schema
- **WHEN** a valid runtime has a supported typed base and a bounded optional extension whose schema the reader does not support
- **THEN** the reader can use the typed base, the owner record retains the opaque extension, and the extension fields are omitted from the reader's projection

#### Scenario: Resource extension exceeds the aggregate budget
- **WHEN** the combined extensions exceed the namespace, encoded-byte, depth or total-object-key budget
- **THEN** the host rejects the mutation without changing the resource or its revision

#### Scenario: Projection uses declared fields and current grants
- **WHEN** a reader selects fields from a known extension schema
- **THEN** the host returns only fields declared by that schema and permitted by the reader's current policy

### Requirement: Sensitive and custom sharing remains separately scoped
Sensitive/custom datasets MUST use a separate persisted review bound to the exact source, recipient and dataset. The review MUST specify allowed fields and history/live delivery. A common grant MUST NOT widen it; plugin RPC MUST NOT create or widen policy. Neither kind of grant authorizes recipient persistence or retention; durable copies require separate consent.

#### Scenario: Sensitive sharing stays bound to the reviewed source, recipient and fields
- **WHEN** the user approves fields and history/live delivery for one source-to-recipient dataset pair
- **THEN** only that recipient receives those fields through the approved delivery paths; other recipients, datasets and fields remain denied, and the policy does not grant durable retention

### Requirement: Publisher-key changes isolate data and require reviewed migration
A changed publisher key MUST establish a distinct identity. Old data MUST remain isolated until the user explicitly reviews and requests migration of compatible data. The host MUST preserve source provenance and MUST NOT automatically migrate secrets or permissions.

#### Scenario: Publisher key is re-trusted
- **WHEN** the user trusts a changed publisher key
- **THEN** old data and grants remain inaccessible to the new identity until any separate authorized migration or grant is completed

#### Scenario: The user previews and confirms a migration
- **WHEN** the user requests a preview for a re-trusted publisher identity
- **THEN** the host reports the old and new fingerprints, the active profile, per-dataset eligible/conflicting/incompatible counts and logical sizes, private entry counts and any rows it cannot copy, without mutating data or exposing values, paths or secrets, and requires explicit confirmation bound to that profile and epoch before copying only the compatible data

#### Scenario: Migration never widens access or deletes the source
- **WHEN** a confirmed migration copies compatible private entries and durable records
- **THEN** the original rows keep their source/version provenance and remain in place, secrets and grants are not migrated, and the new identity needs fresh sharing and retention reviews before a consumer can read the migrated data

#### Scenario: A migration is rolled back
- **WHEN** the user confirms a rollback of one completed migration
- **THEN** only that migration's copies are removed from the new identity, the old identity's data and copies the user protected since stay, and another profile is never affected

### Requirement: Shared save-resource scope requires explicit review
The host MUST bind each shared emulator save resource to the authenticated plugin, publisher and profile and its host-resolved backing handle. The host MUST resolve the complete affected game/installation set and require explicit user consent bound to that exact set, resource and revisions before creating or changing the scope.

#### Scenario: The user reviews the full affected-game scope
- **WHEN** a plugin proposes to create or widen a shared memory-card resource used by multiple games or installations
- **THEN** the host presents the complete host-resolved affected set and approved backing location for explicit consent, and records the decision against the exact authenticated identity, resource and revisions

#### Scenario: A plugin attempts to widen an approved scope
- **WHEN** a plugin changes the backing handle, runtime binding or affected-game set after review
- **THEN** the host refuses the mutation or requires a fresh user review before applying it; existing grants do not silently widen

### Requirement: Backup and restore coordinate with host-observed resource use
The host MUST coordinate shared-resource access with host-issued use leases for supervised runtime process trees and platform checks against approved runtime executable identities. Unsafe backup/restore MUST be denied while use is active or unknown. Plugin-reported activity MUST NOT establish that a resource is idle.

#### Scenario: Restore races with a supervised emulator launch
- **WHEN** a restore holds the exclusive resource lease while a supervised runtime attempts to use the same resource
- **THEN** the restore and launch are serialized, and the runtime cannot use the resource until the restore commits or aborts

#### Scenario: An emulator is active or its state is unknown
- **WHEN** a backup/restore operation targets a resource with an active supervised lease, a matching externally observed approved runtime process, or indeterminate process state
- **THEN** the host refuses the unsafe operation with an actionable busy/unknown result; plugin-reported inactivity cannot override the refusal

### Requirement: Private persistence retention is reviewed and never crosses an owner
The host MUST apply one keep-or-delete choice to private persistence at uninstall. Keep makes entries inert with revisions and provenance intact; Delete removes only that plugin/profile namespace. Archived entries MUST be invisible to reads, lists, usage, quota and retention, and reuse MUST need a confirmed, profile-matched host review. No choice may affect game files, saves, backups, other owners or the durable pool.

#### Scenario: Keep at uninstall
- **WHEN** the user uninstalls one plugin or bundle component and chooses Keep
- **THEN** its private entries become invisible to reads, lists and usage and a reinstalled package needs a separate reviewed reuse before those values are readable again

#### Scenario: Delete at uninstall
- **WHEN** the user chooses Delete for one plugin or bundle component
- **THEN** only that plugin/profile private namespace is removed and every other profile, plugin, game file, live save and backup archive is unchanged

#### Scenario: Reuse is unconfirmed or for another profile
- **WHEN** reuse of archived private entries is requested without confirmation or with a different active profile
- **THEN** the host fails closed and changes nothing; only a confirmed, profile-matched review restores the entries

### Requirement: Host-wide cleanup is reviewed and host-only
The host MUST provide a host-only, reviewed cleanup of unused or large plugin data across producers and private stores. A review MUST list candidate owners with sizes, ages, protected and archived counts and effective limits. Deletion MUST require confirmation and a single-use profile-bound token, act only on selected owners, keep protected rows, measure reclaimed bytes and report partial failures. Plugin IPC MUST NOT reach it.

#### Scenario: A candidate is selected without confirmation
- **WHEN** a cleanup apply request omits confirmation, uses an expired or reused token, or names a candidate outside the review
- **THEN** the host rejects the request and deletes nothing

#### Scenario: One selected owner fails
- **WHEN** one selected producer's identity changed or its cleanup fails while another candidate succeeds
- **THEN** the report names the failed candidate and its error, reports the measured reclaimed bytes of the completed candidates, and requires a new review for a retry

#### Scenario: Protected and unselected data
- **WHEN** a reviewed cleanup prunes one owner
- **THEN** protected records and unselected owners, stores and archived rows are unchanged, and the per-namespace automatic retention rules still apply

### Requirement: Plugin storage accounting is host administration
The host MUST report managed physical plugin data locations, their measured on-disk allocation and overhead, the quota-charged logical bytes and the effective retention limits to its own settings surface. Accounting MUST be host-only: no plugin RPC or wire message carries a managed path, and plugin usage stays logical. Slow work MUST run off the UI thread without blocking unrelated settings. Without a host policy editor the screen shows the effective limits read-only.

#### Scenario: The user opens the storage accounting screen
- **WHEN** the signed-in user opens the host plugin settings
- **THEN** the screen lists each managed private or durable file with its physical allocation, the logical bytes it holds, the effective limits and whether the file is shared pool-wide

#### Scenario: A plugin asks for its usage
- **WHEN** a plugin reads private or durable usage through ResourceHost
- **THEN** it receives record counts, logical bytes, estimates and limits only, never a managed path or an administrative cleanup identifier

#### Scenario: A slow review runs while the user navigates
- **WHEN** storage accounting or a cleanup review is still running
- **THEN** the rest of the plugin settings stays usable and nothing is deleted without the confirmed, single-use review
