# Proposal

## Why

With automatic login to the computer, the app shows the sign-in page after each start, although the session is still in the
keyring. The app starts with the desktop, before the keyring has the name `org.freedesktop.secrets` on the bus, and the bus cannot
start every keyring by that name. The app takes the answer for a computer without a keyring, and for no session. It was seen
with KWallet, and any keyring that starts late can do it. Also, the app stops waiting for the password of the keyring after two
minutes. After an automatic login, nobody may be there.

## What Changes

- When no keyring runs yet, the app keeps the library of the last account in view and asks again for one minute. The sign-ins
  of the stores and of Google Drive wait too.
- Reading a sign-in waits for the password as long as the keyring runs. When the user closes the app, that wait has a limit.
- A keyring that runs but does not answer is an error. A sign-in no longer goes to the private file then.
- After a sign-in is saved, Settings shows where it is now. A sign-in that goes to the keyring leaves no copy in the private file.

## Out of scope

- Starting or choosing a keyring, or unlocking one without a password.

## Capabilities

### Modified Capabilities

- `desktop-auth`: more scenarios of "Restore and validate the session", and no old copy in "Protected session persistence".
- `desktop-store-accounts`: a keyring that starts late, in "Automatic session refresh".

## Impact

- `packages/os`: `shim/linux/desktop.c`, `shim/work.c`, `shim/work.h`, `native.blood`, `desk.blood`, `desk_tests.blood`. `packages/account`: `auth.blood`.
- `packages/engine`: a new `keyring.blood`, `core.blood`, `accounts.blood`, `keeper.blood`, `serve.blood`, `jobs.blood`, `work.blood`,
  `cloudwork.blood`, tests.
- `docs/development.md`, `docs/linux-verification.md`.
