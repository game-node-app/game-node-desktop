## MODIFIED Requirements

### Requirement: Steam Linux execution facts

On Linux the Steam scan SHALL report, for every installed game, whether it runs natively or
through Proton, the effective tool or runtime, and whether native Linux and Windows builds exist,
using the files, precedence and fields in `docs/steam-linux-execution.md`. It SHALL NOT write
Steam files or use the network, SHALL omit a fact it cannot establish except where the last-known
rule applies, and SHALL still list the game.

#### Scenario: Native game and its runtime
- **WHEN** a game is installed as its Linux build and runs in a Steam Linux Runtime
- **THEN** the record reports native execution, names the runtime when known, and reports a native build

#### Scenario: Proton game and its version
- **WHEN** a game is installed as its Windows build and Steam resolves a Proton tool for it
- **THEN** the record reports Proton execution and the tool's proper name, such as `Proton 9.0`

#### Scenario: Both builds exist
- **WHEN** a game publishes a native Linux build and a Windows build and the user runs it through Proton
- **THEN** the record reports Proton execution, the Proton tool, and that the native build is available

#### Scenario: Per-app tool choice
- **WHEN** the user selected a compatibility tool for one app in Steam's properties
- **THEN** that tool wins over Steam's default mapping for that app

#### Scenario: Default tool
- **WHEN** a Windows-only app has no per-app choice and Steam's default mapping applies
- **THEN** the record reports the default Proton tool instead of leaving the game unknown

#### Scenario: No Proton default
- **WHEN** a Windows build has neither a per-app choice nor a global Proton default
- **THEN** the record reports the Windows build and omits the Proton tool name instead of inventing one

#### Scenario: Two Steam accounts
- **WHEN** two local Steam accounts have different platform overrides for the same game
- **THEN** only the most recently used account's override is considered, and it decides the record's
  reported platform unless it is stale

## ADDED Requirements

### Requirement: A stale Steam platform record

The Steam scan SHALL ignore the platform override of `compat.vdf` when the user chose no tool for the game and the installed
depots with a known system are all for the other system. Shared depots and depots of add-ons SHALL NOT count. When the
installed depots name both systems or none, the override SHALL count.

#### Scenario: Back to the default before the first start

- **WHEN** the user returned a game from Proton to Steam's default, the Linux build is installed, and `compat.vdf` still names
  Windows
- **THEN** the record reports native execution and the Linux runtime

#### Scenario: Depots of both systems

- **WHEN** `compat.vdf` names Windows and the installed depots are for Windows and for Linux
- **THEN** the record reports Proton

#### Scenario: Proton chosen and the update still waits

- **WHEN** the user chose a Proton tool and the Linux depot is still installed
- **THEN** the record reports Proton with the chosen tool
