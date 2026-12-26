# Proposal

## Why

A change of status or collection for many games sends three requests in series for each game, and many favorites send one
request each. Thirty games take about half a minute on a slow line, and a large library reaches GameNode's limit of
300 requests a minute.

## What Changes

- A status or a collection that the user sets for two or more games goes to GameNode in groups of up to 1,000 games, with
  the routes that GameNode has for this. Favorites go in groups too.
- GameNode makes no entry in the feed and gives no XP for a group. A change of one game keeps both.
- The app remembers which waiting changes were made for many games.
- A server without these routes gets the games one at a time, as before.

## Out of scope

- Adding many games: GameNode has no route for it.

## Capabilities

### Modified Capabilities

- `desktop-offline`: changes of many games go together.
- `desktop-favorites`: many favorites go together.
- `desktop-local-state`: the mark of a waiting change.

## Impact

- `packages/library`, `packages/account`, `packages/engine`, `packages/store` (migration 16) and `packages/mock`.
- No change of the server.
