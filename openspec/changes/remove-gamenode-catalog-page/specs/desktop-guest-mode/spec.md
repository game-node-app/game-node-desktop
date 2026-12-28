# Spec Delta

## MODIFIED Requirements

### Requirement: Automatic match without an account
Without an account the app SHALL look up the store ids of its games and match them to GameNode games the same way as with an account. The search of the match dialog SHALL work without an account.

#### Scenario: Store id maps to a game
- **WHEN** GameNode maps the store id of a game to one GameNode game
- **THEN** the entry gets that match and its cover

#### Scenario: Store id maps to several games
- **WHEN** the lookup gives more than one GameNode game for the store id
- **THEN** the entry stays without an automatic match and the match dialog lists those games first

#### Scenario: Store game without a usable id
- **WHEN** an installed store game has no id that GameNode can look up
- **THEN** its title is not searched by itself, only when the user selects the game or opens Match
