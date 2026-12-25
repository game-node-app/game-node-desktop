# Spec Delta

## ADDED Requirements

### Requirement: The sign-in window stays for the time of its manifest
The sign-in window of a store SHALL stay open for the whole time that the store's manifest gives, 600
seconds when it gives none. No other limit SHALL close it earlier. A window that reaches its time SHALL
be recorded as timed out and not as closed by the user.

#### Scenario: A slow sign-in
- **WHEN** the user finishes the sign-in after eight minutes in a window that may stay for ten
- **THEN** the store account is connected

#### Scenario: The time is over
- **WHEN** the user does nothing until the time of the window is over
- **THEN** the window closes, the sign-in ends as timed out, and the account stays as it was before
