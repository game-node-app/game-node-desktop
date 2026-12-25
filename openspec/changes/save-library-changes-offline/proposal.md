# Proposal

## Why

The library works without a connection, but its GameNode part does not. Status, collections, additions and ratings
are off while GameNode cannot be reached, and a request that fails loses the change.

## What Changes

- An addition, a status, a collection change and a rating are saved on this computer before they are sent. They stay
  after a restart and go to GameNode when it can be reached.
- A missing answer keeps a change; only a refusal takes it back, and the user is told.
- One monitor knows whether GameNode can be reached. It learns this from real requests and does not poll while all is well.
- The app shows that it is offline, how many changes wait, and Try now. A waiting change can be taken back.
- A start without a connection shows the last account as signed in.

## Out of scope

- Signing in, the catalog search, matching, creating a collection, sending captures, and undoing an addition that GameNode
  already has: they still need a connection.
- Merging the text of reviews, and telling the user about a change that was made on the website at the same time.
- A sync without a server between the computers of a user.

## Capabilities

### New Capabilities

- `desktop-offline`: saved changes, how they are sent, the connection, and what the user sees of both.

### Modified Capabilities

- `desktop-ratings`, `desktop-account-library`, `desktop-auth`, `desktop-library`, `desktop-session-recap`,
  `desktop-favorites`, `desktop-settings`: what works offline and what a failure means.
- `desktop-local-state`: the waiting changes in the database.

## Impact

- `packages/library`, `packages/engine`, `packages/account`, `packages/store` (migration 11), `packages/contract`,
  `packages/views`, `packages/mock`, `packages/i18n` and `packages/pluginlab`.
- No change of the server or its requests.
