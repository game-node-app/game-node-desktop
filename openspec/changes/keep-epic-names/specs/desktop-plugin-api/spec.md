# Spec Delta

## ADDED Requirements

### Requirement: A broken stored value is no value
When a file in the private storage of a plugin is not one whole JSON value, `storage.get` SHALL answer with the value `null`,
as for a key that does not exist.

#### Scenario: File cut by a power loss
- **WHEN** a plugin asks `storage.get` for a key whose file is empty or cut
- **THEN** it gets `{"value":null}` at once and can store a new value
