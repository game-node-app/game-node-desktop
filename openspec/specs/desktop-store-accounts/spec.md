# desktop-store-accounts Specification

## Purpose

Connect a store account through an isolated web sign-in, protect and refresh the resulting
credential, and show a clear connection state without affecting installed games. The sign-in, the
credential and the games are the store's plugin; the application runs the account for any provider
whose manifest declares one.

## Requirements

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
- **WHEN** the application runs on Linux
- **THEN** the Epic provider is loaded, and its account card offers sign-in as on Windows

#### Scenario: GOG on Linux
- **WHEN** the application runs on Linux
- **THEN** the GOG provider is not loaded, so no GOG account card exists

### Requirement: Isolated web sign-in window

Store sign-in SHALL happen in a window of a separate helper program that the application starts for
that attempt, so that the application itself never loads a web engine. The window SHALL load the
store's own HTTPS page, SHALL use a temporary profile that is deleted afterwards, and SHALL allow
navigation only to the hosts that the manifest names.

#### Scenario: Successful sign-in
- **WHEN** the user starts Steam sign-in and completes Steam's login, including any Steam Guard step
- **THEN** the window closes, the session is checked, and the account becomes connected

#### Scenario: User cancels or closes
- **WHEN** the user closes the sign-in window, chooses Cancel, or the attempt expires
- **THEN** no credential is saved and the previous account state returns

#### Scenario: External link
- **WHEN** the sign-in page opens a link of a host that the manifest does not name
- **THEN** the link opens in the system browser and the sign-in window stays on the store

#### Scenario: Main window
- **WHEN** a store page is shown during sign-in
- **THEN** it is shown in the sign-in window only, never in the main window

### Requirement: The credential comes from the manifest

The plugin SHALL give back the store credential, which is either the cookies that the manifest names,
at the addresses it names, or the value of the manifest's page script, as Epic's authorization code
is. A credential that the store refuses SHALL NOT be kept when it can be used only once.

#### Scenario: Steam cookies
- **WHEN** Steam sign-in ends at the store page
- **THEN** the plugin returns the named cookies as one credential

#### Scenario: Epic authorization code
- **WHEN** the Epic sign-in page reaches the redirect page with an authorization code
- **THEN** the plugin returns that code and the session behind it

### Requirement: Protected session credential

On a successful sign-in the application SHALL keep the credential in a slot separate from the
GameNode session: the Windows Credential Manager on Windows, the Secret Service on Linux, or, when
no Secret Service exists, a private file readable only by the current user. The credential SHALL NOT
be written to the settings database, a log, an error message or a snapshot.

#### Scenario: OS keyring available
- **WHEN** sign-in succeeds and the OS credential service is available
- **THEN** the credential is stored there and Stores names the keyring

#### Scenario: Linux without Secret Service
- **WHEN** sign-in succeeds on Linux with no Secret Service
- **THEN** the credential is stored in a user-only private file and Stores warns that it is not
  encrypted

#### Scenario: Credential cannot be saved
- **WHEN** storing the credential fails or the service is locked
- **THEN** the connection works for this run only, Stores reports that it will not be restored, and
  no unencrypted fallback is written on Windows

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

### Requirement: Account status and actions

The application SHALL expose one state per store account: not connected, checking, signing in,
connected, expired, unreachable, or credential error. It SHALL show the account identity, the last
check, the available actions and the credential storage method. State SHALL be shown by text and
icon, never by colour alone.

#### Scenario: Connected
- **WHEN** the account is connected
- **THEN** Stores shows the account name, the last check, the storage method, and offers Sync now
  and Sign out

#### Scenario: Expired
- **WHEN** the session has expired
- **THEN** Stores explains that installed games still work and offers Sign in again and Remove saved
  sign-in

#### Scenario: Unreachable
- **WHEN** the store cannot be reached
- **THEN** Stores explains that the saved library is shown and offers Try again

#### Scenario: Credential error
- **WHEN** the saved credential cannot be read or the keyring is locked
- **THEN** Stores offers Try again, Sign in again and Remove saved sign-in

#### Scenario: While signing in
- **WHEN** a sign-in window is open
- **THEN** the card offers Show sign-in window and Cancel

### Requirement: Status checks are fresh and non-blocking

The application SHALL check the stored session when Stores is opened if the last check is older than
five minutes, and when the user asks. A check or a catalogue sync SHALL run outside the interface
thread, SHALL NOT start a second one while it runs, and SHALL NOT block another topic or the library.

#### Scenario: Stores opened after a while
- **WHEN** the user opens Stores and the last check is older than five minutes
- **THEN** a check starts and the card shows progress until it finishes

#### Scenario: Stores opened right after a check
- **WHEN** the user opens Stores within five minutes of a check
- **THEN** the stored state is shown without another request

#### Scenario: Repeated refresh
- **WHEN** the user asks for a refresh while a check runs
- **THEN** no second request starts and the running result is used

### Requirement: Sign-out clears the store account

Sign-out SHALL delete the stored credential and the session in memory. When the manifest's `login`
declares a sign-out, the application SHALL also ask the plugin to end the session at the store. The
owned and shared games of that account SHALL leave the library, and installed games, matches and
covers SHALL stay. A failed deletion SHALL be reported, and the application SHALL NOT claim that a
restart stays signed out.

#### Scenario: Sign-out succeeds
- **WHEN** the user signs out of Steam
- **THEN** the account is not connected, owned and shared Steam games leave the library, and
  installed Steam games remain

#### Scenario: Sign-out deletion fails
- **WHEN** the credential cannot be deleted
- **THEN** Stores reports the failure and does not say that the account was forgotten

#### Scenario: Late sign-in result
- **WHEN** a sign-in window from an earlier attempt reports success after a sign-out
- **THEN** it does not reconnect the account

### Requirement: Account changes replace the catalogue

When a check or a sync identifies a different store account than the stored one, the application
SHALL clear the previous account's owned, shared and achievement facts before applying the new
catalogue. A failure after the identity change SHALL NOT leave the previous account's games visible
as owned.

#### Scenario: Switch accounts
- **WHEN** the user signs in with a different Steam account
- **THEN** the previous account's owned and shared games and achievements are cleared and the new
  catalogue is applied

#### Scenario: New account cannot load its catalogue
- **WHEN** the account changes but the catalogue request then fails
- **THEN** the previous account's owned and shared games are not shown

### Requirement: A stopped plugin has no account actions

A store plugin that the user stopped SHALL keep its saved games and its account card, but its
sign-in, checks and catalogue syncs SHALL NOT run until the user starts it again.

#### Scenario: Stopped store
- **WHEN** the user stops the Steam plugin and then opens Stores
- **THEN** the account card shows the stored state and its actions do not start a check or a sign-in

### Requirement: Credential failures are secret-free

Errors, logs and snapshots SHALL name the failure without the credential, the session, the full
store response or the complete account address.

#### Scenario: Store page cannot be parsed
- **WHEN** the store page or the JSON no longer has the expected shape
- **THEN** the account shows a localized "the store changed its response" message and the log holds
  no token or cookie

#### Scenario: Network failure
- **WHEN** a store request fails
- **THEN** the error names a connection problem and no request header is logged
