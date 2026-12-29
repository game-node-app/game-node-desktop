# Spec Delta

## MODIFIED Requirements

### Requirement: Protected session persistence
The application SHALL persist the session token in Windows Credential Manager on Windows or Secret Service on Linux. Only when Linux has no Secret Service SHALL it use a credential file accessible only to the current user. Tokens SHALL NOT be written to the ordinary settings database.

#### Scenario: Keyring is available
- **WHEN** sign-in succeeds with the OS credential service available
- **THEN** the credential is stored in that service and Settings identifies keyring storage
- **AND** an older copy of it in the private file is deleted

#### Scenario: Linux has no Secret Service
- **WHEN** sign-in succeeds on Linux without a Secret Service implementation
- **THEN** the token is stored in a private file with user-only permissions and Settings discloses the fallback

#### Scenario: Storage is locked or persistence fails
- **WHEN** the configured credential service exists but is locked or writing the credential fails
- **THEN** the application reports the persistence failure without silently switching to an unprotected store or claiming that restart restoration will work

### Requirement: Restore and validate the session
On startup the application SHALL restore a persisted session and obtain the signed-in identity from GameNode. An expired or revoked session SHALL return to sign-in. Temporary network failure SHALL preserve the stored credential and allow retry without treating it as rejected. While retrying, the application SHALL show that account as signed in with its cached library, and SHALL save changes until verification succeeds.

#### Scenario: Restart signed in
- **WHEN** the application restarts with a valid stored credential and GameNode is reachable
- **THEN** it shows the signed-in user and their library without another browser sign-in

#### Scenario: Keyring answers late
- **WHEN** the application restarts for a signed-in user and the keyring is slow or waits for its password
- **THEN** it shows that user and their cached library at once, sends nothing to GameNode, and goes on when the session is read
- **AND** saving changes and closing the application do not wait for the keyring

#### Scenario: Keyring starts late
- **WHEN** the application starts for a signed-in user and no keyring runs yet, as after an automatic login to the computer
- **THEN** it shows that user and their cached library and asks for the session again for up to one minute, without starting a keyring of its own choice
- **AND** it goes on when a keyring runs, and otherwise opens the guest library with the sign-in page in view

#### Scenario: Nobody is there to give the password
- **WHEN** the keyring runs and asks for its password
- **THEN** the application restores the session when the user gives the password, however long that takes

#### Scenario: Sign-out while no keyring runs
- **WHEN** the user signs out during the wait for a keyring that does not run
- **THEN** the application signs out, stops asking, and says that the saved session could not be deleted
- **AND** a keyring that starts later does not complete that sign-out: the session stays in it, and the next start can restore it

#### Scenario: Closing while the password is not given
- **WHEN** the user closes the application while a sign-out or a credential to save waits behind the password of the keyring
- **THEN** each question for the password has a limit of two minutes in all, and the application ends after it

#### Scenario: Keyring has no session
- **WHEN** the keyring answers that there is no session, or cannot be read
- **THEN** the application hides the cached library of the last account and opens the guest library, with the sign-in page in view

#### Scenario: Nobody was signed in
- **WHEN** the application starts and no last account is known
- **THEN** the guest library opens after the keyring told that there is no session

#### Scenario: Sign-out before the session is read
- **WHEN** the user signs out while a keyring runs and did not answer yet
- **THEN** the library of the account is hidden at once, and the session is ended here and at GameNode when the keyring answers

#### Scenario: Session is rejected
- **WHEN** GameNode rejects the restored credential as invalid or expired
- **THEN** the application clears the rejected local credential, hides the cached library of that account, and offers sign-in or going on without an account

#### Scenario: Network unavailable during restoration
- **WHEN** restoring a session fails because GameNode is temporarily unreachable
- **THEN** the application retains the credential, shows that it is offline, and tries again by itself and on Try now
- **AND** it shows the last signed-in account's cached library, where Play, Install, Add to GameNode, status, collections and ratings work and matching is disabled
- **AND** Settings/About remains accessible

#### Scenario: Verification succeeds after an offline start
- **WHEN** a retry verifies the session for the same account
- **THEN** the library stays open, waiting changes are sent, and network actions become available

#### Scenario: Verified account differs from the cached one
- **WHEN** the verified session belongs to a different account than the cached library
- **THEN** the cached library of the previous account is replaced by the verified account's library
