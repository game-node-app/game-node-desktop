# Spec Delta

## ADDED Requirements

### Requirement: Packages of a kept lock are there
Before a repository task compiles with a `package.lock` that it did not write in the same run, it SHALL make sure
that the locked packages are on the computer, and SHALL download those that are missing. When none is missing, it
SHALL NOT need the network.

#### Scenario: A restored view in CI
- **WHEN** a job restores the views of a former run on a computer without the packages of Blood
- **THEN** the task downloads the packages and compiles

#### Scenario: The program of the tasks
- **WHEN** the source of the tasks changed, and the restored cache has the former program and its lock
- **THEN** `scripts/gnb` downloads the packages and builds the new program

#### Scenario: Work without a network
- **WHEN** the packages are on the computer and there is no network
- **THEN** the task compiles
