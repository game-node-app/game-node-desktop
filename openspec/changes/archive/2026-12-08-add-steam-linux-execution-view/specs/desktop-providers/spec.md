# Spec Delta

## ADDED Requirements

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
- **THEN** the most recently used account's override decides the record's reported platform

### Requirement: Execution facts survive an unreadable scan

When a required local Steam source is unreadable or unsupported, the scan SHALL keep the execution
facts it last resolved for an installed game instead of clearing them, and SHALL NOT invent facts
for a game that never had them. The next scan that reads every source SHALL replace the retained
facts, including removing a fact that no longer applies.

#### Scenario: Transient unreadable source
- **WHEN** a scan cannot read a required local file but a previous scan resolved facts for the same installed game
- **THEN** the record keeps the last known execution facts instead of dropping the badge

#### Scenario: First scan has no facts
- **WHEN** the first scan cannot read the required sources
- **THEN** no execution facts are reported and the games still appear

#### Scenario: Next readable scan replaces them
- **WHEN** a later scan reads every source and the game's build or tool changed
- **THEN** the record reports the new facts, including the absence of a build that no longer exists

#### Scenario: Custom compatibility tool
- **WHEN** the resolved tool is a custom tool declared under the Steam root's `compatibilitytools.d`
- **THEN** the record reports that tool's declared display name

#### Scenario: Tool outside the Steam root
- **WHEN** the selected tool is not declared in the root's `compatibilitytools.d`
- **THEN** the record names it by its sanitized mapping id instead of a generic `Proton`

#### Scenario: Forced build platform
- **WHEN** the user forced the Windows build of a dual-build game
- **THEN** the record reports Proton execution even though a native build exists

#### Scenario: Shared depot does not misclassify the build
- **WHEN** a native game's manifest also installs a shared Steamworks depot or a DLC depot
- **THEN** the record still reports native execution instead of classifying the game as a Windows build

#### Scenario: Unsupported local data
- **WHEN** the app cache has a version or layout the host does not support, or a needed file is unreadable
- **THEN** the affected facts are absent, the games still appear, and no network request or Steam write happens

#### Scenario: Several Steam installations
- **WHEN** native and Flatpak Steam both list the same library folder
- **THEN** each game's facts are read from the Steam installation that produced its record

### Requirement: Provider details action

A manifest MAY declare an optional `details` URI action, validated like the URI form of `launch`
and `install`; an executable details declaration is invalid. The application SHALL open only the
URI that template produces, as one argument without a shell, and SHALL refuse to open when the
manifest declares none or a required field is missing. Details SHALL NOT change Play or Install.

#### Scenario: Steam game page
- **WHEN** the Steam provider declares its details action and the user opens a game's details
- **THEN** the OS opens `steam://nav/games/details/<id>` and nothing else runs

#### Scenario: No details declaration
- **WHEN** a provider manifest has no details action
- **THEN** no details entry point is offered for its games

#### Scenario: Missing template field
- **WHEN** the details template needs a field the record lacks
- **THEN** the action is unavailable, explains why, and nothing is opened

#### Scenario: Reserved characters
- **WHEN** a details template value contains reserved characters
- **THEN** the value is encoded and the URI keeps its scheme, authority and structure

#### Scenario: Executable details declaration
- **WHEN** a manifest declares an executable details action instead of a URI
- **THEN** the manifest is rejected with a diagnostic and other providers still load

#### Scenario: Missing handler
- **WHEN** the OS has no handler for the details scheme or opening fails
- **THEN** the application shows a localized error and leaves the library unchanged
