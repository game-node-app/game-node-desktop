# Proposal

## Why

The sign-in page says about the use without an account: "Your games and your play time stay on this PC." This reads as if the app worked only on the computer. It does not: it finds covers and details on GameNode by the titles of the games, and a local-only app is not a goal.

## What Changes

- The note loses this sentence. It keeps what matters for the choice: the games and the play time go to the account after a later sign-in.

## Out of scope

- What the app sends, and when.
- Technical details in the app. The README, Privacy, has them.

## Impact

- `auth.guestNote` in `packages/i18n/texts.json` and its catalogue. No other text makes this claim about the whole app.
- Stacked on the pull request with the specifications of the Blood edition, which adds `desktop-guest-mode`.
