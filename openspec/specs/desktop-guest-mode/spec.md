# desktop-guest-mode Specification

## Purpose

Let a person use the app without a GameNode account, with the library, the play time and the diary on this computer, and
give all of it to the account that signs in later.

## Requirements

### Requirement: Use the app without an account
The sign-in page SHALL offer to use the app without an account. Without one, the user SHALL be able to scan the library,
start games, connect stores, measure play time, write a diary and see the summary.

#### Scenario: First start without an account
- **WHEN** nobody is signed in and the user chooses Use without an account
- **THEN** Home opens with the games of this computer

#### Scenario: Play
- **WHEN** the user plays a game without an account
- **THEN** its session is on Home, in the diary and in the summary

### Requirement: What needs an account says so
Without an account the app SHALL NOT read or change a GameNode library, send play time or favourites, set a rating or send
captures. The controls for these SHALL say that they need an account.

#### Scenario: Add to GameNode
- **WHEN** a user without an account selects a matched game
- **THEN** adding it to GameNode is off and says why

#### Scenario: No play time is sent
- **WHEN** a user without an account ends a session
- **THEN** no total goes to GameNode

### Requirement: Automatic match without an account
Without an account the app SHALL look up the store ids of its games and match them to GameNode games the same way as with an account. The search of the GameNode catalogue SHALL work without an account.

#### Scenario: Store id maps to a game
- **WHEN** GameNode maps the store id of a game to one GameNode game
- **THEN** the entry gets that match and its cover

#### Scenario: Store id maps to several games
- **WHEN** the lookup gives more than one GameNode game for the store id
- **THEN** the entry stays without an automatic match and the match dialog lists those games first

#### Scenario: Store game without a usable id
- **WHEN** an installed store game has no id that GameNode can look up
- **THEN** its title is not searched by itself, only when the user selects the game or opens Match

### Requirement: Invite without pressure
Home SHALL offer a guest to sign in or to create an account and SHALL say what that is good for. The app menu SHALL offer
the sign-in too. The app SHALL NOT ask for an account in order to go on.

#### Scenario: Card on Home
- **WHEN** a user without an account has games in the library
- **THEN** Home has a card that offers the sign-in, and everything else on the page works

### Requirement: The account gets the data of the guest
When a user signs in, the account SHALL get the sessions, notes, chosen matches, favourites, hidden games and library entries
of the guest. What the account already says about a game SHALL stay. An account without its own library layout SHALL also get
the layout and the saved views. Nothing SHALL then stay with the guest.

#### Scenario: Sign in later
- **WHEN** a user played ten minutes without an account and signs in
- **THEN** the session and its time belong to the account

#### Scenario: Keyring answers late
- **WHEN** the guest has data at a start with a last account, and the session is not read yet
- **THEN** the data stays with the guest until the session is found, and the library of the account opens after it moved

#### Scenario: Different match
- **WHEN** the guest and the account chose different matches for the same entry
- **THEN** the match of the account stays

#### Scenario: Favourite of the guest
- **WHEN** a guest marked a favourite and signs in with the sync on and explained
- **THEN** the favourite is kept and goes to GameNode

### Requirement: The library stays during the sign-in
The games SHALL stay in view while the sign-in waits for the browser. A sign-in that is cancelled or fails SHALL change
nothing in the data of the guest.

#### Scenario: Cancel the sign-in
- **WHEN** a guest starts a sign-in and cancels it
- **THEN** the library, the sessions and the notes are as before

### Requirement: Sign-out returns to the guest
After a sign-out the app SHALL show the sign-in page. When the user goes on without an account, the library SHALL be that of the
guest, without the sessions, notes, ratings and recaps of the account. The data of the account SHALL stay on this computer for
its next sign-in.

#### Scenario: Go on after a sign-out
- **WHEN** a user with play time signs out and chooses Use without an account
- **THEN** the installed games are there without the play time that the account had measured

#### Scenario: Sign out and in again
- **WHEN** a user signs out and later signs in with the same account
- **THEN** the sessions and notes of the account are there again
