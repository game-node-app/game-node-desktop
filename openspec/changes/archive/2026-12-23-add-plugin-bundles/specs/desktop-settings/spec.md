# Spec Delta

## MODIFIED Requirements

### Requirement: Third-party plugin management in Stores
The Stores panel SHALL extend its plugin inventory with separate official and third-party attribution and actions to import, enable, disable, review permissions, check/review updates and remove third-party packages. It SHALL show active version, publisher fingerprint, compatibility and failure status without adding a new navigation topic. A bundle SHALL appear as one entry with one review and one uninstall while activation remains per component. The MVP activation controls apply to provider packages. An installed provider-free extension whose process runtime is unsupported SHALL remain disabled; the inventory SHALL explain runtime unavailability in the user's locale and SHALL NOT offer activation.

#### Scenario: Import example plugin
- **WHEN** the user selects Install plugin and chooses a reference package
- **THEN** the panel shows package validation progress and opens a review containing identity, publisher, license and requested permissions before activation

#### Scenario: Plugin inventory while signed out
- **WHEN** the user opens Stores from Settings/About without a signed-in account
- **THEN** installed third-party packages and compatibility are shown read-only, and import, activation, grants, Configure, update and removal controls are unavailable with a localized sign-in prompt

#### Scenario: Official plugin selected
- **WHEN** the user selects Steam in the inventory
- **THEN** its existing official attribution/details remain and third-party permission or update controls cannot alter its grants or bundled binary

#### Scenario: Import review and publisher trust
- **WHEN** the user selects a local plugin package
- **THEN** an asynchronous host command stages and validates the archive without executing its payload, and the UI reviews identity, version, compatibility, license, requested permission scopes and publisher fingerprint before installation; first-key trust requires confirmation of the displayed fingerprint and changed keys require explicit re-trust

#### Scenario: Extension package is installed before runtime support
- **WHEN** the user selects an installed extension package while provider-free process supervision is unavailable
- **THEN** the inventory shows that its runtime is unavailable, exposes no enable action, and still permits package removal without implying the package is running

#### Scenario: Permission scopes are host-validated
- **WHEN** a signed-in user saves permission decisions for a third-party plugin
- **THEN** the host derives requests and allowed scopes from the active verified manifest, defaults every undecided scope to denied, atomically persists the complete decision set and rejects stale profile or grant-revision writes

#### Scenario: Lifecycle commands fail without optimistic state
- **WHEN** import, activation, disable, permission replacement or removal fails
- **THEN** the UI retains the last host-reported inventory and permission snapshot, shows an actionable failure state, and refreshes state from the host instead of presenting the requested mutation as successful

#### Scenario: Bundle inventory and uninstall
- **WHEN** a bundle with a discovery provider and a launch extension is installed
- **THEN** one entry shows the bundle name, version, publisher and each component's status, its review groups permissions by component, and one uninstall action removes both after a single retention choice
