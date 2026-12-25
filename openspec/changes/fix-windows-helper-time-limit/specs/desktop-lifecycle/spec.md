# Spec Delta

## ADDED Requirements

### Requirement: Each helper program has its own time limit
The application SHALL give each program that it runs and waits for a time limit that fits its work, or
no limit where a stop would damage user data. A program that is stopped at its limit SHALL be reported
as timed out, separate from every exit code, and with the same meaning on Windows and Linux.

#### Scenario: A helper that hangs
- **WHEN** a helper with a limit of 300 seconds does not end
- **THEN** it is stopped and its caller gets the result "timed out", not an exit code

#### Scenario: A helper that ends with code 1
- **WHEN** a helper ends by itself with code 1 before its limit
- **THEN** its caller gets code 1 and not "timed out"
