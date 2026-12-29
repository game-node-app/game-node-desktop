# Spec Delta

## MODIFIED Requirements

### Requirement: Restore and validate the session
On startup the application SHALL restore a persisted session and obtain the signed-in identity from GameNode. An expired or revoked session SHALL return to sign-in. Temporary network failure SHALL preserve the stored credential and allow retry without treating it as rejected. While retrying, the application SHALL show that account as signed in with its cached library, and SHALL save changes until verification succeeds.

#### Scenario: Restart signed in
- **WHEN** the application restarts with a valid stored credential and GameNode is reachable
- **THEN** it shows the signed-in user and their library without another browser sign-in

#### Scenario: Keyring answers late
- **WHEN** the application restarts for a signed-in user and the keyring is slow or waits for its password
- **THEN** it shows that user and their cached library at once, sends nothing to GameNode, and goes on when the session is read
- **AND** saving changes and closing the application do not wait for the keyring

#### Scenario: Automatic login to the computer
- **WHEN** the application starts with the desktop session before KWallet runs, and KWallet then asks for its password
- **THEN** the application waits for KWallet, or starts it, and does not take its absence for a missing session
- **AND** it restores the session when the user gives the password, however long that takes

#### Scenario: Another keyring starts late
- **WHEN** the application starts for a signed-in user and no keyring runs yet
- **THEN** it shows that user and their cached library and asks for the session again for up to one minute
- **AND** it goes on when the keyring runs, and otherwise opens the guest library with the sign-in page in view

#### Scenario: Sign-out while no keyring runs
- **WHEN** the user signs out during that wait
- **THEN** the application signs out and says that the saved session could not be deleted

#### Scenario: Keyring has no session
- **WHEN** the keyring answers that there is no session, or cannot be read
- **THEN** the application hides the cached library of the last account and opens the guest library, with the sign-in page in view

#### Scenario: Nobody was signed in
- **WHEN** the application starts and no last account is known
- **THEN** the guest library opens after the keyring told that there is no session

#### Scenario: Sign-out before the session is read
- **WHEN** the user signs out while the keyring did not answer yet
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
