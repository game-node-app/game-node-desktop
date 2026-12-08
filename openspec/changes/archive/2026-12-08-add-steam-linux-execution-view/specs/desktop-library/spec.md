# Spec Delta

## ADDED Requirements

### Requirement: Execution badge in list rows and grid cards

A list row or grid card whose entry reports execution SHALL show a compact badge: `Native` plus
the runtime and version when known for a native entry, or the Proton tool's proper name (or
`Proton` when unknown). A Proton entry with a native build SHALL add a `Native build available`
hint in its list row's flag line. The badge SHALL carry the full fact in its accessible label and
tooltip, keep installed, running, shared, favorite and hidden indicators visible, and not appear
without facts.

#### Scenario: Native entry
- **WHEN** a Steam row reports native execution in a Steam Linux Runtime
- **THEN** its badge names the runtime and version next to `Native`, such as `Native - sniper 3.0`

#### Scenario: Runtime name unavailable
- **WHEN** the native runtime's codename or version cannot be resolved
- **THEN** the badge falls back to the runtime's proper name and keeps `Native`

#### Scenario: Grid card
- **WHEN** the library is shown as a grid
- **THEN** every cover with execution facts carries the same badge and its title stays visible below the cover

#### Scenario: Proton entry
- **WHEN** a Steam row reports Proton execution with the tool name `Proton 9.0`
- **THEN** its badge reads `Proton 9.0`

#### Scenario: Custom tool name
- **WHEN** the resolved tool is a custom build such as `GE-Proton9-25`
- **THEN** the badge shows that name instead of a generic `Proton`

#### Scenario: Native build available
- **WHEN** an installed Proton entry also publishes a native Linux build
- **THEN** its list row adds a `Native build available` hint in the same flag line as the badge

#### Scenario: No execution facts
- **WHEN** an entry has no execution facts
- **THEN** the row and any grid card show no badge and their other indicators are unchanged

#### Scenario: Long tool name
- **WHEN** the tool or runtime name is longer than the badge can show
- **THEN** the badge truncates and the full text stays available to assistive technology and on hover

### Requirement: Execution filter facet

When at least one loaded entry reports execution, the filter popover SHALL offer an Execution
facet with `Native` and `Proton` and, when some entries lack facts, `Unknown`. Several choices
SHALL be alternatives inside the facet, the facet SHALL intersect the other facets, each option
SHALL show its faceted count, and the choice SHALL produce an active-filter chip and persist in
the layout and saved views. Without any reported execution the facet SHALL NOT be offered.

#### Scenario: Show only native games
- **WHEN** the user selects `Native` in the Execution facet
- **THEN** only entries that run natively are shown

#### Scenario: Combine with store and search
- **WHEN** Store: Steam, Installed and `Proton` are active and the user searches a title
- **THEN** only installed Steam Proton entries whose title matches are shown

#### Scenario: Faceted counts
- **WHEN** Store: Steam is active and the user looks at the Execution facet
- **THEN** each option shows how many entries it would leave with the other active facets applied

#### Scenario: Entries without facts
- **WHEN** some entries from a provider that reports execution lack facts, while other providers never report it
- **THEN** `Unknown` is offered and selects only the entries from the reporting provider that lack facts

#### Scenario: No execution data
- **WHEN** no loaded entry reports execution, such as a Windows or non-Steam library
- **THEN** the facet is not offered and no filter is written

#### Scenario: Remembered choice
- **WHEN** the user applies the facet, saves a view and restarts
- **THEN** the saved view and the remembered layout restore the same Execution choice

#### Scenario: Clear one facet
- **WHEN** the user removes the Execution chip
- **THEN** only that facet is cleared and the rows update

### Requirement: Execution section in the detail pane

The detail pane SHALL show an Execution section when the entry reports execution. It SHALL name
the mode, the tool or Linux runtime, and SHALL state whether the other build exists when known: a
native Linux build for a Proton entry, or a Windows build, so it can be tried through Proton, for
a native entry. It SHALL omit a fact it does not know, SHALL show no Execution section for an
entry without facts, and SHALL NOT write to the store.

#### Scenario: Native entry
- **WHEN** a native Steam game is selected
- **THEN** the section reads `Native` with its Steam Linux Runtime and, when a Windows build exists, says the game can also run through Proton

#### Scenario: Proton entry with a native build
- **WHEN** a Steam game runs through Proton and publishes a native Linux build
- **THEN** the section reads `Proton` with its tool name and says a native Linux build is available

#### Scenario: No facts
- **WHEN** a Steam entry has no execution facts while the Execution facet is offered
- **THEN** the pane shows no Execution section and no guessed mode, and the entry is found under Unknown in the facet

### Requirement: Open in Steam from the execution section

When the entry's provider declares a details action, the Execution section SHALL offer an action
that opens it, so the user can change the choice in the provider's own client. The action SHALL be
unavailable with a localized reason when the template cannot be filled or the OS has no handler,
and it SHALL NOT change Play or Install.

#### Scenario: Open the game in the store client
- **WHEN** the user chooses the details action on a Steam entry
- **THEN** the OS opens the game's page in Steam and GameNode writes nothing

#### Scenario: Unavailable action
- **WHEN** the details URI cannot be filled or no handler is registered
- **THEN** the action is disabled or reports a localized error and the library is unchanged
