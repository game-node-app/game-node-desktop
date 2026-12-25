# Spec Delta

## ADDED Requirements

### Requirement: The details name the origin of a match
For a matched game, the detail pane SHALL say if the match came from the id of the store, from the title
and year, or from a choice.

#### Scenario: Match by the id of the store
- **WHEN** GameNode knows the store id of a game and the user opens its details
- **THEN** the details say that the match came from the id of the store, not from the title

### Requirement: Not a game follows the match actions
Marking an entry as not a game SHALL have the same condition as the match search: a verified session for
a user with an account. When it is not met, the action SHALL be disabled with the reason, so that a user
never makes a choice that cannot be changed back at that moment.

#### Scenario: Offline
- **WHEN** GameNode cannot be reached and the user opens the details of an unmatched game
- **THEN** both Match and Not a game are disabled, with one explanation
