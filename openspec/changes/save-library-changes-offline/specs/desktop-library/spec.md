# Spec Delta

## MODIFIED Requirements

### Requirement: Library opens from local data
The library SHALL be shown from local data before any network request finishes, and SHALL stay usable
while GameNode or a store is unreachable. While a session is not verified or the network is down,
matching and the GameNode search SHALL be unavailable, with an explanation, and changes of the GameNode library SHALL
be saved for later. Cached
installed, owned and shared facts SHALL stay visible after a failed store request.

#### Scenario: Offline after a verified session
- **WHEN** GameNode becomes unreachable while the user is signed in
- **THEN** the library, covers, Play and Install keep working, changes are saved for later, and matching and search say that GameNode cannot be reached

#### Scenario: Without an account
- **WHEN** nobody is signed in
- **THEN** the guest library opens from local data, Play, Install, matching and the GameNode search work, and Add to GameNode says that it needs an account

#### Scenario: Steam offline
- **WHEN** Steam cannot be reached while the cached Steam catalog exists
- **THEN** the cached Steam entries, covers, Play and Install keep working and the library shows a connection banner

#### Scenario: No cached catalog
- **WHEN** the application starts offline and Steam was never synced
- **THEN** only installed games are shown and Steam's account state explains that it could not be checked

### Requirement: Steam account attention in the library
When a store account needs re-authentication or cannot be reached, or GameNode is offline, the library SHALL show a banner in the matching tone explaining that the saved library is shown, with an action: Sign in again (opens Settings > Stores), or Try now (asks again). The affected store SHALL show an attention icon in the sidebar and its state in the status bar. Banners SHALL NOT block Play, Install, search, sort or selection, and SHALL be dismissible for the session.

#### Scenario: Expired session
- **WHEN** Steam rejects the stored session
- **THEN** the library keeps the cached Steam entries, shows a warning banner to sign in again, and the Steam sidebar item shows an attention icon

#### Scenario: Steam unreachable
- **WHEN** Steam cannot be reached during a sync
- **THEN** the library keeps the cached Steam entries and shows a connection banner with Try now

#### Scenario: GameNode unreachable
- **WHEN** GameNode cannot be reached and two changes wait
- **THEN** the banner says that two changes are saved on this computer and offers Try now

#### Scenario: Action opens Stores
- **WHEN** the user activates Sign in again
- **THEN** Settings opens on the Stores topic with that store's account card visible

#### Scenario: Recovered
- **WHEN** the session is restored or a later sync succeeds
- **THEN** the banner and attention icon disappear without reloading the library

#### Scenario: Dismissed
- **WHEN** the user dismisses a banner
- **THEN** it stays hidden until the application restarts or the same problem appears again after recovering
