# Spec Delta

## MODIFIED Requirements

### Requirement: Favorites sync with GameNode
When sync is active — the switch is on, its explanation has been dismissed, and the session is verified — the application SHALL read the account's favorite games from GameNode and SHALL send each local favorite change. Two or more changes SHALL go together, up to 1,000 games at a time, and one at a time when GameNode does not take them together. A local change that GameNode has not confirmed SHALL take precedence over the server value. A completed read SHALL make the local set match the server for games with no pending change. A failed or incomplete read SHALL change nothing.

#### Scenario: Server favorite appears locally
- **WHEN** sync becomes active and GameNode reports a game as favorite
- **THEN** its local entries show the favorite state without a user action

#### Scenario: Local favorite is sent
- **WHEN** the user favorites a matched game while sync is active
- **THEN** GameNode receives the new favorite state for that game

#### Scenario: Many favorites
- **WHEN** the user favorites 1,260 games while sync is active and one of them is not in the GameNode library
- **THEN** GameNode gets them in two groups, 1,259 are confirmed, and the one stays pending

#### Scenario: Local change wins over a stale server value
- **WHEN** the user removes a favorite locally and a read still returns it as favorite before the removal is confirmed
- **THEN** the local removal stays and is sent again

#### Scenario: Server removal appears locally
- **WHEN** a read completes and a game is no longer a favorite on GameNode, with no pending local change
- **THEN** its local entries stop showing the favorite state

#### Scenario: Read fails
- **WHEN** the favorite read fails or returns only some pages
- **THEN** local favorites are unchanged and the read is retried later
