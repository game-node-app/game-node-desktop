# Spec Delta

## ADDED Requirements

### Requirement: Persist waiting changes per account
The local database SHALL keep, per account, each change of a library entry and each rating that GameNode does not have, in tables of their own. A sign-out and a new complete read of the account library SHALL keep them.

#### Scenario: Restart
- **WHEN** a status and a rating wait and the application restarts
- **THEN** both are applied before any network request finishes

#### Scenario: A database of an older version
- **WHEN** a database without these tables is opened
- **THEN** they are made empty and the other data is unchanged
