# Spec Delta

## ADDED Requirements

### Requirement: Persist play execution history

The database SHALL store play history in its own table, added by an ordered migration, with one row
per play: the account, library key, matched game, source, platform, start and checkpoint times, end
time, mode, runtime, tool and evidence. Queries SHALL be account-scoped. Upgrading an existing
database SHALL keep every playtime session, total and setting unchanged, and a failed migration
SHALL roll back and keep the previous schema.

#### Scenario: Upgrade an existing database
- **WHEN** a database with recorded sessions and totals upgrades
- **THEN** the new table exists, the existing rows are byte-for-byte unchanged and history starts empty

#### Scenario: Fresh database
- **WHEN** the application starts without a database
- **THEN** the table is created with the other ordered migrations

#### Scenario: Migration fails
- **WHEN** the history migration cannot be applied
- **THEN** it rolls back, the previous schema and data remain usable and the failure is reported
