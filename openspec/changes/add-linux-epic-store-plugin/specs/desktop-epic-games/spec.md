## ADDED Requirements

### Requirement: Linux Epic discovery

On Linux the Epic provider SHALL discover installed games from the native launcher's
`installations.jsonl`, using the last complete record for each installation. It SHALL return a
stable `epic:<artifactId>` record with its install location and catalogue fields. A missing
launcher SHALL be a successful empty scan; an unknown layout SHALL fail only the Epic provider and
preserve its previous records.

#### Scenario: An installed Epic game

- **WHEN** the native launcher records a complete installation for Torchlight II
- **THEN** the provider returns an `epic:<artifactId>` record with `/data/.../Torchlight2` as its
  install location and `namespace`/`itemId` fields

#### Scenario: The launcher is not installed

- **WHEN** no native launcher or `installations.jsonl` exists
- **THEN** the scan succeeds with an empty result and does not clear other providers

#### Scenario: An incomplete or superseded record

- **WHEN** the last record for an installation has `complete: false`, or a later record replaces it
- **THEN** only the last complete record is scanned; an incomplete install is not a game

#### Scenario: The preview layout changes

- **WHEN** the launcher's data is present but its layout is not recognized
- **THEN** the Epic provider reports the layout error, keeps its previous records and does not
  invent installations from arbitrary folders

#### Scenario: Unreadable or oversized metadata

- **WHEN** the install records exceed the bounds or cannot be parsed
- **THEN** the provider reports the explicit failure without exposing private launcher data

### Requirement: Linux Epic account, catalogue and play time

The Linux provider SHALL reuse the generic WebView sign-in, the provider secret slot, refresh
rotation, owned-catalogue sync, namespace matching and the `epicgames` play-time source. It SHALL
NOT read the launcher's cookies, tokens or private WebView storage.

#### Scenario: Sign in on Linux

- **WHEN** the user signs in through the isolated Epic WebView
- **THEN** the refresh token is stored in the provider's secret slot, the access token stays in
  memory, and the generic account card shows the connected account

#### Scenario: Catalogue and play time after restart

- **WHEN** the app restarts with a stored Epic refresh token
- **THEN** the account is restored, the owned catalogue syncs, and the `epicgames` totals include
  the unknown-last-played case

### Requirement: Linux Epic actions require a registered launcher handler

Play and Install SHALL keep the `com.epicgames.launcher://` handoff. The host SHALL open it only
when a desktop handler is registered; otherwise the action SHALL fail with actionable integration
guidance and SHALL NOT spawn the AppImage, Wine/Proton or any executable. The launcher SHALL run
the game through Proton.

#### Scenario: The desktop handler is registered

- **WHEN** Play or Install is requested and `com.epicgames.launcher` resolves to the launcher
- **THEN** the registered launcher opens the reviewed URI and owns Proton execution

#### Scenario: The desktop handler is missing

- **WHEN** Play or Install is requested without a registered handler
- **THEN** the action is refused with guidance to integrate the AppImage/desktop entry and no
  process is started

### Requirement: Linux running game and elapsed time

On Linux the Epic provider SHALL identify a running game from the Proton wrapper's
`-epicapp=<artifactId>` argument and the `/compat/runtime/` path, and SHALL attribute the wine and
game processes through the parent chain. The engine SHALL start the session at the earliest process
start and show elapsed time until the tree exits. A process without that evidence SHALL start no
Epic session.

#### Scenario: A running Torchlight II

- **WHEN** the launcher runs Torchlight II through `proton waitforexitandrun` with
  `-epicapp=<artifactId>`
- **THEN** the game is shown as running, the title names Torchlight II and the elapsed timer starts
  at the earliest process start

#### Scenario: The game tree ends

- **WHEN** the Proton wrapper, wineserver and game processes exit
- **THEN** the session ends and its elapsed time is kept for play time

#### Scenario: An unrelated program

- **WHEN** a program with no Epic id and no game `cwd` runs
- **THEN** no Epic session starts

### Requirement: Windows Epic behaviour is unchanged

The Linux target and adapter SHALL NOT change the Windows target, roots, discovery, actions or
package layout. Windows tests and acceptance are not required by this change.

#### Scenario: Windows build

- **WHEN** the Epic provider runs on Windows
- **THEN** its registry/ProgramData discovery, URI actions and package layout are unchanged; this
  change does not exercise or accept them
