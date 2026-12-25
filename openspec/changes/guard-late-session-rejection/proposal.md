# Proposal

## Why

A user who signs out and signs in again can be thrown out a moment later. A request of the old session may still be on
its way. The server ended that session, so the request comes back as refused. The app takes this as a refusal of the
**new** session: it signs the user out and deletes the new credential from the computer.

## What Changes

- Every session that GameNode verified gets a number, and every request to GameNode carries the number of its session.
- A refusal counts only when its number is that of the present session. A late one is ignored.
- A refused request that was sent without a session never ends one.

## Out of scope

- Stopping the requests of the old session. They end by themselves in at most 20 seconds each.
- The sessions of the stores: they have such a number already (`gen`).
- What a refusal of the present session does. It signs out as before.

## Capabilities

### Modified Capabilities

- `desktop-auth`: one added requirement. No present requirement changes.

## Impact

- `packages/account`: `api.blood`, `auth.blood`, `tests_tests.blood`.
- `packages/engine`: `core.blood`, `work.blood`, `localwork.blood`, `pluginwork.blood`, `play.blood`, `measured.blood`,
  `journal.blood` and tests.
- No change of the contract, the screens, the texts, the database, the plugin protocol or the requests on the wire.
