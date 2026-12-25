# Proposal

## Why

- **The tray icon can come late.** When GameNode starts with Windows, the taskbar may not be ready and the icon cannot be added. The app then says that it has no tray: closing the window ends the app, and the start options disappear from Settings. When the taskbar is ready, the icon is added, but the app is not told. The user sees an icon, and closing the window still ends the app and stops the measure of play time.
- **The sign-in address is not given back.** GameNode takes `app.gamenode:` addresses while a sign-in runs. If no other program of this user had the address, nothing is given back: GameNode keeps it until it is uninstalled. If another program registered it for all users, that program stays hidden. This is not what `docs/development.md` says.

## What Changes

- When Windows makes the taskbar again, the app adds its icon and tells the engine if there is a tray now.
- After a sign-in, GameNode gives the address back: to the former program of this user, or by removing its own entry, so that a registration for all users is visible again.
- It gives back only what is still its own. If another program took the address meanwhile, nothing changes.
- An entry that an earlier version or a crash left is removed at the next start.
- A second sign-in does not lose the name of the former program.

## Out of scope

- The registration for all users. GameNode reads it for nothing and never writes it.
- Sign-in without this address.
- The tray on Linux. The Linux behaviour of the address stays as it is.

## Impact

- `packages/os` (`shim/windows/desktop.c`, `setup.blood`), `packages/engine` (`core`, `jobs`, `work`, tests).
- No database migration: `app_state.previous_scheme_handler` stays. No new text.
