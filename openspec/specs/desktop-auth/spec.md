# desktop-auth Specification

## Purpose

Authenticate GameNode Desktop users through the existing GameNode browser flow while keeping credentials out of ordinary local application data and rejecting unsolicited callbacks.

## Requirements

### Requirement: Sign-in through the system browser
The application SHALL start sign-in using the existing GameNode mobile authentication contract and open the system browser. It SHALL accept success or failure through `app.gamenode://` without rendering web content in the application.

#### Scenario: Successful sign-in
- **WHEN** the user starts sign-in and completes an existing GameNode provider flow in the browser
- **THEN** the matching callback authenticates the application, persists its session credential, and opens Home with the library of the signed-in user

#### Scenario: Sign-in cannot complete
- **WHEN** opening the browser fails, the provider rejects sign-in, the attempt expires, or the user cancels
- **THEN** the application remains signed out, presents a localized status, and permits another sign-in attempt

### Requirement: Bind callbacks to the initiated attempt
The application SHALL accept authentication results only for its current, unexpired sign-in attempt and exact expected callback target. It SHALL reject malformed, unsolicited, mismatched, expired, and replayed callbacks without replacing the active session. Credentials and complete callback URLs SHALL NOT appear in logs or errors.

#### Scenario: Callback from the initiated browser flow
- **WHEN** a callback has the expected scheme, target, and correlation value for the active attempt
- **THEN** the application validates the returned session with GameNode before accepting the identity
- **AND** that attempt cannot be consumed a second time

#### Scenario: Callback is unsolicited or replayed
- **WHEN** a callback has no active attempt, a different target or correlation value, expired correlation, invalid credential data, or a previously consumed attempt
- **THEN** it does not authenticate the application or change its session
- **AND** any diagnostic excludes the callback credential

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

### Requirement: Sign-out clears local authentication
Sign-out SHALL clear persisted credentials, in-memory identity, and pending sign-in attempts and return the shell to signed out. The application SHALL also attempt to invalidate the current server session. Server unavailability SHALL NOT prevent local sign-out, and unsuccessful credential deletion SHALL be reported.

#### Scenario: Sign-out while online
- **WHEN** the signed-in user signs out with GameNode reachable
- **THEN** the current server session is invalidated and local authentication is removed
- **AND** restarting the application does not restore that session

#### Scenario: After the sign-out
- **WHEN** the sign-out ends
- **THEN** the sign-in page opens, the library of the account is hidden, and the user can go on without an account in the guest library

#### Scenario: Sign-out while offline
- **WHEN** the user signs out while GameNode is unreachable
- **THEN** local authentication is removed and the application explains that server invalidation could not be confirmed
- **AND** a late callback from a prior attempt cannot sign the user back in

### Requirement: Reopen the browser for a pending sign-in
While a sign-in started from this application is waiting for the browser, the application SHALL show that it is waiting and SHALL offer opening the browser again and cancelling. Opening again SHALL open the same attempt's address, so a callback from either browser tab completes the same attempt. It SHALL NOT start a new attempt or extend the attempt's expiry.

#### Scenario: Browser tab was closed
- **WHEN** the user closed the sign-in tab and chooses Open again
- **THEN** the default browser opens the same sign-in address and completing it signs the user in

#### Scenario: Reopen fails
- **WHEN** opening the browser again fails
- **THEN** a localized error is shown and the attempt keeps waiting until it completes, is cancelled or expires

#### Scenario: Cancel while waiting
- **WHEN** the user chooses Cancel sign-in while waiting
- **THEN** the attempt ends, a later callback for it is ignored, and the provider buttons are available again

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
