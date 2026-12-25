# Proposal

## Why

The sign-in page says about the use without an account: "Your games and your play time stay on this PC." This is not exact. The app looks for covers and details on GameNode, and for this it sends the titles of the games. The README says so; the app does not.

The app does not aim to work without GameNode, so the lookup stays as it is. The user only has to know about it.

## What Changes

- The sign-in page says that covers and details come from GameNode, and that the titles of the games are sent for this.
- *Settings > Account & sync* says the same while nobody is signed in.

## Out of scope

- A switch, a question or a message for the lookup.
- Any change of what is sent or when.

## Impact

- `packages/i18n/texts.json` and its catalogue, `packages/views` (`signin`, `settings`).
- No change in the engine, the database or the requests.
- Stacked on the pull request with the specifications of the Blood edition, which adds `desktop-guest-mode`.
