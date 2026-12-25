## MODIFIED Requirements

### Requirement: The manifest decides which store has an account

The application SHALL offer an account only for a loaded provider whose manifest declares `login`.
A store whose manifest declares none SHALL show no account card and no sign-in action. An account
SHALL NOT be needed to list the games installed on this PC.

#### Scenario: No account connected
- **WHEN** a provider with a `login` block has no stored credential
- **THEN** its account is shown as not connected and sign-in is offered

#### Scenario: Provider without a login
- **WHEN** a loaded provider declares no `login` block
- **THEN** no account card or sign-in action is shown for it

#### Scenario: Installed games without an account
- **WHEN** no store account is connected
- **THEN** the provider still lists the games installed on this PC

#### Scenario: Epic Games on Linux
- **WHEN** the application runs on Linux with the Epic package present
- **THEN** the Epic account card exists and offers the sign-in
