# Spec Delta

## ADDED Requirements

### Requirement: The user knows about the lookup
The app SHALL say, where the use without an account is offered and in the settings of the account while nobody is signed in,
that it sends the titles of the games to GameNode to find covers and details.

#### Scenario: Sign-in page
- **WHEN** the sign-in page offers the use without an account
- **THEN** the note there says that the library and the play time stay on this computer, and that the titles are sent

#### Scenario: Settings of a guest
- **WHEN** a user without an account opens Account & sync
- **THEN** the page says what is sent and what for

#### Scenario: Settings with an account
- **WHEN** a signed-in user opens Account & sync
- **THEN** the page has the list of what is synced, without the note for a guest
