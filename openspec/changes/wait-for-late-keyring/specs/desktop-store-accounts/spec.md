# Spec Delta

## MODIFIED Requirements

### Requirement: Automatic session refresh

On startup with a stored credential, and before each catalogue sync, the application SHALL ask the
plugin to check the session. The plugin SHALL give back the account identity and the credential to
keep, which may be a rotated one. The application SHALL keep a checked session for a short time and
reuse it instead of checking again.

#### Scenario: Restart with a valid session
- **WHEN** the application starts with a credential that the store still accepts
- **THEN** the account becomes connected without another sign-in and the catalogue sync starts

#### Scenario: Keyring answers late
- **WHEN** the application starts and the keyring did not give the credential yet
- **THEN** a store with a known account shows as checking, and its catalogue sync starts after the credential is read and checked

#### Scenario: Keyring starts late
- **WHEN** the application starts, a store has a known account, and no keyring runs yet
- **THEN** the store shows as checking and the application asks for the credential again for up to one minute
- **AND** without a keyring after that minute, the store shows as not connected and the user can sign in again

#### Scenario: Sign-in before the credential is read
- **WHEN** the user signs in to a store before the keyring gave the old credential
- **THEN** the new sign-in stays, and the old credential is used only when the window closes without a sign-in

#### Scenario: Rotated cookie
- **WHEN** the store returns a new credential while checking
- **THEN** the new value replaces the stored one

#### Scenario: Expired or revoked session
- **WHEN** the store reports the session as logged out or refuses the credential
- **THEN** the account becomes expired, the dead credential is deleted, and the saved library stays

#### Scenario: Store unreachable
- **WHEN** the store page or API cannot be reached
- **THEN** the credential is kept, the account becomes unreachable, and the saved library stays
