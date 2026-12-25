# Spec Delta

## ADDED Requirements

### Requirement: Only a refusal of the present session ends it
When GameNode refuses a request, the application SHALL end the session and delete its credential only if the request was sent in the session that is signed in now. A refusal of a request from an earlier session, or of a request sent without a session, SHALL NOT change the sign-in state or the stored credential.

#### Scenario: Late answer after a new sign-in
- **WHEN** a request of the old session is still open, the user signs out and in again, and the old request is refused
- **THEN** the user stays signed in and the new credential stays stored, also after a restart

#### Scenario: Request without an account
- **WHEN** a request that was sent before the sign-in is refused after it
- **THEN** the user stays signed in

#### Scenario: The present session is refused
- **WHEN** a request of the session that is signed in now is refused
- **THEN** the application signs out, deletes the credential and says that the session was refused
