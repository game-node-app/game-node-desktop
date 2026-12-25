## ADDED Requirements

### Requirement: The ids of the application are reserved

A package or a bundle that the user installs SHALL NOT have the id `org.gamenode` or an id below it. The application SHALL
refuse it with the code `reserved`.

#### Scenario: The id of the application itself

- **WHEN** a package that the user installs has the id `org.gamenode`
- **THEN** it is refused as reserved

#### Scenario: An id with another name

- **WHEN** a package that the user installs has the id `org.gamenodes.shelf`
- **THEN** the id is accepted
