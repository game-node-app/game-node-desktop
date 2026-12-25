# desktop-epic-games Specification

## Purpose

Describe how the official Epic Games Store plugin discovers installed games and handles account, catalogue, launch and running-game behaviour on Linux and Windows.

## Requirements

### Requirement: Linux Epic discovery

On Linux the Epic provider SHALL discover installed games from the native launcher's
`installations.jsonl`, using the last record for each installation when it is complete. It SHALL return a
stable `epic:<artifactId>` record with its install location and catalogue fields. A missing
launcher SHALL be a successful empty scan; an unknown layout SHALL fail only the Epic provider and
preserve its previous records.

#### Scenario: An installed Epic game

- **WHEN** the native launcher records a complete installation of a game
- **THEN** the provider returns an `epic:<artifactId>` record with its install folder and the
  namespace and catalogue item

#### Scenario: The name of an installed game

- **WHEN** an installed game was in the games of the account before
- **THEN** its record has that name; otherwise it has the title from the launcher's list of games or the
  name of the install folder, never the id

#### Scenario: An installed add-on

- **WHEN** a game is installed with an add-on, and no Epic account is connected
- **THEN** only the game is in the library

#### Scenario: Header and unfinished line

- **WHEN** the file starts with the header of version 1, or its last line is still being written
- **THEN** the complete records are read and the scan succeeds

#### Scenario: The launcher is not installed

- **WHEN** no native launcher or `installations.jsonl` exists
- **THEN** the scan succeeds with an empty result and does not clear other providers

#### Scenario: An incomplete or superseded record

- **WHEN** the last record for an installation has `complete: false`, or a later record replaces it
- **THEN** the last record decides, and an installation whose last record is incomplete is not a game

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

On Linux the Epic provider SHALL identify a running game from the last folder of
`STEAM_COMPAT_DATA_PATH` in a process of the launcher's own Proton. The engine SHALL start the session
at the earliest start of the processes that belong to the game, and show elapsed time until they end.
A process without that evidence SHALL start no Epic session.

#### Scenario: A running game

- **WHEN** the launcher runs an installed game in its Proton
- **THEN** the game is shown as running and the elapsed timer starts at the earliest process that
  belongs to it

#### Scenario: The game ends

- **WHEN** the processes of the game end
- **THEN** the session ends and its elapsed time is kept for play time

#### Scenario: The launcher ends before the game

- **WHEN** the launcher ends while the game goes on
- **THEN** the game stays running and its session continues

#### Scenario: Proton of another store

- **WHEN** a Steam game runs in the Proton of Steam
- **THEN** no Epic session starts

### Requirement: Windows Epic behaviour is unchanged

The Linux target and adapter SHALL NOT change the Windows target, roots, discovery, actions or
package layout. Windows tests and acceptance are not required by this change.

#### Scenario: Windows build

- **WHEN** the Epic provider runs on Windows
- **THEN** its registry/ProgramData discovery, URI actions and package layout are unchanged; this
  change does not exercise or accept them
