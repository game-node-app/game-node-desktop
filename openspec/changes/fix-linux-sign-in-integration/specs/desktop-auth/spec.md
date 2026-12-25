## ADDED Requirements

### Requirement: The registration of the sign-in address is checked

When a sign-in starts, the application SHALL register itself for `app.gamenode` and check the result. When the registration
fails, the waiting window SHALL say so and name a step that can help. The sign-in SHALL go on. On Linux the entry SHALL be in
the `applications` folder of `XDG_DATA_HOME`, or of `~/.local/share` when that is not set.

#### Scenario: The desktop tool is missing

- **WHEN** a sign-in starts on Linux and `xdg-mime` is not installed
- **THEN** the browser opens, and the waiting window says that it may not come back to GameNode and which tool is missing

#### Scenario: Another program keeps the address

- **WHEN** another program is still the handler after the registration
- **THEN** the waiting window says so, and a callback that arrives still completes the sign-in

#### Scenario: Another data folder

- **WHEN** `XDG_DATA_HOME` names another folder
- **THEN** the entry is written there, and removing the application deletes it there

### Requirement: Copies of the application on Linux

On Linux each copy of the application SHALL have its own entry for the sign-in address. After its sign-in, a copy SHALL give the
address back to the program that had it, also when that is another copy. Removing one copy SHALL NOT delete the entry of
another one.

#### Scenario: A second copy signs in

- **WHEN** a second copy completes a sign-in while the first copy was the handler
- **THEN** the first copy is the handler again and its entry is unchanged

#### Scenario: The former copy is gone

- **WHEN** the former handler is an entry of a copy whose program does not exist any more
- **THEN** that entry is deleted and does not get the address back

### Requirement: A keyring without a default collection

When the Secret Service has no default collection, the application SHALL ask it to make one before it saves a sign-in. The
password SHALL be asked by the keyring, never by the application. Without a new collection, the application SHALL report that
the sign-in was not saved, and SHALL NOT use a file instead.

#### Scenario: The user makes the collection

- **WHEN** a sign-in is saved without a default collection and the user completes the window of the keyring
- **THEN** the sign-in is in the keyring and is there after a restart

#### Scenario: The user closes the window

- **WHEN** the user closes the window of the keyring
- **THEN** the application says that the sign-in will not survive a restart, and writes no file with it

#### Scenario: Reading a sign-in

- **WHEN** the application starts and the keyring has no default collection
- **THEN** no window of the keyring opens
