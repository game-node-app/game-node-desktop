# Spec Delta

## ADDED Requirements

### Requirement: Steam pictures come from the place that has them for every game

When Steam's web interface names a picture of an achievement in Steam's old place for community pictures, the Steam plugin
SHALL answer with the address of the same picture in the present place. Any other address SHALL stay as Steam gave it.

#### Scenario: Newer game
- **WHEN** Steam names an old address for the picture of a game whose pictures are only in the present place
- **THEN** the plugin answers with the present address, and the list shows the picture

#### Scenario: Other address
- **WHEN** Steam names an address that is not in the old place
- **THEN** the plugin answers with that address unchanged
