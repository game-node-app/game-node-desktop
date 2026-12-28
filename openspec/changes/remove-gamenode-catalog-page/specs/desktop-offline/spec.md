# Spec Delta

## MODIFIED Requirements

### Requirement: What needs a connection says so
Signing in, connecting a store, matching, creating a collection, sending captures, and undoing an addition that GameNode has SHALL need a connection. The application SHALL NOT keep them for later, and SHALL say why they are unavailable or that they failed.

#### Scenario: New collection offline
- **WHEN** the user creates a collection without a connection
- **THEN** an error shows and the typed name stays
