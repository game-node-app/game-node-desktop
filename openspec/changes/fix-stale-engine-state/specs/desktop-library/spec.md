# Spec Delta

## ADDED Requirements

### Requirement: A deleted collection is left
When a complete read of the account library no longer has the collection that is the active scope, the application SHALL change the scope to All games and remember it. A failed read SHALL NOT change the scope. The other filters, the search and the order SHALL stay.

#### Scenario: Collection deleted on the website
- **WHEN** a collection is open in the library, it is deleted on the website, and the next read of the account library ends
- **THEN** the library shows All games, without a restart

#### Scenario: The read fails
- **WHEN** the read of the account library fails while a collection is open
- **THEN** the collection stays open with the games known before
