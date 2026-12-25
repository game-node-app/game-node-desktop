# Proposal

## Why

Settings shows "SHA-256 verified" next to every tool package that the app downloaded. When the release has no published
digest, nothing was compared: the app only stored the digest that it calculated itself. The user then trusts a check that
did not happen.

## What Changes

- A package counts as verified only when its digest was compared with the one that the release publishes.
- A package that an earlier version downloaded loses the claim until it is compared with a published digest.

## Out of scope

- Refusing a release without a digest. It still has to come from GitHub and to be a whole archive.
- The digest that the app keeps to see that a package on the disk did not change. It stays.

## Capabilities

### Modified Capabilities

- `desktop-game-tools`: one added requirement. The scenario "Unverified archive" already asks for this result.

## Impact

- `packages/engine`: `toolwork.blood` and its tests.
- No change of the contract, the screens, the texts or the database.
