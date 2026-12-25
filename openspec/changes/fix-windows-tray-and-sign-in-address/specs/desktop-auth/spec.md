# Spec Delta

## ADDED Requirements

### Requirement: The sign-in address is given back
On Windows the application SHALL register itself for `app.gamenode:` addresses of the user only while a
sign-in is pending. After it ends, the application SHALL restore the former program of the user, or remove
its own entry when there was none. It SHALL change nothing when the entry is not its own any more. An
entry left by a crash SHALL be removed at the next start.

#### Scenario: No former program
- **WHEN** a sign-in ends and no program of this user had the address before
- **THEN** the entry of GameNode is removed, and a program that is registered for all users gets the
  address again

#### Scenario: A former program
- **WHEN** the user starts a sign-in, starts it again, and then finishes it
- **THEN** the program that had the address before the first sign-in has it again

#### Scenario: Another program took the address
- **WHEN** another program registers itself while a sign-in is pending
- **THEN** its entry stays when the sign-in ends

#### Scenario: The application was stopped by force
- **WHEN** the application starts and finds its own entry from an interrupted sign-in
- **THEN** it gives the address back
