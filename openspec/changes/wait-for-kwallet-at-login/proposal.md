# Proposal

## Why

With automatic login in KDE Plasma, the app shows the sign-in page after each start of the computer, although the session is
still in KWallet. The app starts with the desktop, before KWallet has its name on the bus. The bus cannot start
`org.freedesktop.secrets` for KWallet, so the app takes the answer for a computer without a keyring, and for no session.
Also, the app stops waiting for the password of the keyring after two minutes. After an automatic login, nobody may be there.

## What Changes

- The app waits a short time for KWallet, and then starts it.
- Reading a sign-in waits for the password as long as the keyring runs.
- A keyring that runs but does not answer is an error. A sign-in no longer goes to the private file then.

## Out of scope

- Unlocking KWallet without a password.
- Other keyrings that start late and that the bus cannot start, such as KeePassXC.

## Capabilities

### Modified Capabilities

- `desktop-auth`: one more scenario of "Restore and validate the session".

## Impact

- `packages/os`: `shim/linux/desktop.c`, `desk_tests.blood`. `docs/development.md`, `docs/linux-verification.md`.
