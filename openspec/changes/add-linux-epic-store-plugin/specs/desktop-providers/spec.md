## MODIFIED Requirements

### Requirement: Bundled plugins and their systems

A store that comes with the application SHALL be an official plugin in the `plugins` folder beside
the program, and SHALL be loaded only where its manifest names a target. Steam SHALL name Windows
and Linux; Epic Games SHALL name Windows and Linux; GOG and Xbox SHALL name Windows only; Heroic, Lutris and the package manager
plugin SHALL name Linux only.

#### Scenario: Windows stores on Linux
- **WHEN** the application starts on Linux
- **THEN** GOG and Xbox are not loaded, not listed as stores and not available for an account

#### Scenario: Epic on Windows
- **WHEN** the application starts on Windows with the Epic package present
- **THEN** Epic Games is listed as a store with an account, installed games and play time

#### Scenario: Launchers on Linux
- **WHEN** the application starts on Linux with the Heroic and Lutris packages present
- **THEN** both are listed as stores, and on Windows neither is

#### Scenario: Epic on Linux
- **WHEN** the application starts on Linux with the Epic package present
- **THEN** Epic Games is listed as a store with an account, installed games and play time

#### Scenario: Epic on Windows
- **WHEN** the application starts on Windows with the Epic package present
- **THEN** Epic Games keeps its registry/ProgramData discovery, account and play time unchanged

## ADDED Requirements

### Requirement: Missing handler of a store address on Linux

On Linux the application SHALL ask the desktop for the handler of a store address before it opens the
address. Without a handler it SHALL open nothing and say that the store application is missing. When
the desktop cannot be asked, it SHALL open the address as usual.

#### Scenario: No program opens the address

- **WHEN** the user plays a game and no program is registered for the scheme of its store
- **THEN** nothing is opened and the game shows that the store application is not installed or cannot
  be opened

#### Scenario: The desktop cannot be asked

- **WHEN** `xdg-mime` is not available
- **THEN** the address is opened as before

### Requirement: Opening an address does not wait for the store

On Linux the application SHALL hand over the address of a store without waiting for the end of the program that
opens it. An error that the desktop reports at once SHALL be shown. The store application SHALL go on when GameNode
ends.

#### Scenario: The store application was closed

- **WHEN** the user plays a game and the store application starts because of it
- **THEN** Play is complete after some seconds, and other actions work while the store application runs

### Requirement: Linux AppImage handler repair

A provider MAY declare a Linux AppImage launcher with its URI scheme, process base name, display
name and icon. When a Play or Install request finds no handler, or a handler whose desktop `Exec`
does not name the running AppImage, the app SHALL detect that AppImage from the process table, show
its path and offer to register it. Only after confirmation SHALL it write the desktop entry and set
the default handler; it SHALL NOT start the AppImage or Proton itself.

#### Scenario: Missing handler

- **WHEN** the user plays an installed game of an AppImage provider and no handler is registered
- **THEN** the app shows the detected AppImage path and offers to configure the handler

#### Scenario: Handler points elsewhere

- **WHEN** the default handler's desktop `Exec` does not name the running AppImage
- **THEN** the app offers the same repair, and the user can also open the address with that handler

#### Scenario: Confirmation and retry

- **WHEN** the user confirms the detected path
- **THEN** the app writes a desktop entry with that AppImage, registers the scheme, revalidates and
  retries the launch

#### Scenario: Cancel or no AppImage

- **WHEN** the user cancels, or no matching AppImage is running
- **THEN** nothing is registered and no process is started
