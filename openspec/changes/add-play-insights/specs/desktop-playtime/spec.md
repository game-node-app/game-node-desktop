# Spec Delta

## ADDED Requirements

### Requirement: Keep the changes of a store counter
The app SHALL keep each new value of a store counter with the time at which it was read, for each library and entry. It SHALL also keep the store account when that is known. A read with the same value and account SHALL add nothing. The history SHALL stay on this computer.

#### Scenario: Counter grows
- **WHEN** a counter was 10 hours at the last read and is 12 hours now
- **THEN** the history has both values, each with its time

#### Scenario: Equal value
- **WHEN** ten scans read the same value for the same store account
- **THEN** the history has that value once

#### Scenario: Counter goes down
- **WHEN** a store gives a lower value than before
- **THEN** the lower value is kept as a new one, and the older values stay

#### Scenario: Another store account
- **WHEN** another account of the same store connects and its counter has another value
- **THEN** the value is kept with that account, so that the difference does not count as play

#### Scenario: First version with the history
- **WHEN** data of an older version has a counter
- **THEN** its last value becomes the first one of the history, and no older play is invented

#### Scenario: Guest signs in
- **WHEN** an account signs in after the guest library kept values
- **THEN** the values go to that account, next to those that it already has
