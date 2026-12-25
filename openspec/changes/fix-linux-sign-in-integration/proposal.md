# Proposal

## Why

On some Linux systems the sign-in ends without a result, and the app does not say why:

- The browser cannot come back to the app when the address `app.gamenode` was not registered. The app does not notice the
  failure, and the user waits until the attempt expires (GitHub issue #2).
- With another data folder (`XDG_DATA_HOME`), the entry goes to a place where the desktop does not look.
- Two copies of the app share one entry. The callback can open the copy that did not ask, and the first copy never gets the
  address back.
- With a keyring that has no default collection, sign-ins cannot be saved, and the user signs in after every start.
- A store page that shows a check from another host, such as a captcha, shows an empty frame in the sign-in window.

## What Changes

- The entry goes to the applications folder of `XDG_DATA_HOME`, and uninstalling finds it there.
- The app checks the registration. When it failed, the waiting window says what is wrong and what to do. The sign-in goes on.
- Each copy of the app has its own entry, and gives the address back to the copy that had it.
- When the keyring has no default collection, the app asks the keyring to make one. The keyring asks the user.
- Frames inside a page of the store load. The window itself still stays on the hosts of the store.

## Out of scope

- A sign-in without the callback, for example with a code that the user types.
- An AppImage, a Flatpak or packages of distributions for GameNode.
- The handler of the Epic Games Launcher: `add-linux-epic-store-plugin` has it. The design says how both fit together.
- Saving a sign-in in a file when a keyring exists.
- The sign-in window on Windows.

## Impact

- `packages/os`: `setup.blood`, `shim/linux/desktop.c`, `desk_tests.blood`, a new `setup_tests.blood`.
- `packages/engine`: `jobs.blood`, `work.blood`, `core.blood` and tests. `packages/gamenode`: the applications folder.
- `packages/contract`, `packages/views`, `packages/mock`, `packages/i18n`: the reason in the waiting window.
- `packages/login`: `shim/linux/login.c`, `login.h` and a new test.
- `packaging/linux/uninstall.sh`.
- `README.md`, `docs/development.md`, `docs/linux-verification.md`.
- No change of the database: `previous_scheme_handler` already keeps the name of the former entry.
