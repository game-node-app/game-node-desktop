# Proposal

## Why

Three defects in the life of an installed plugin leave the user with a plugin that does not do what its page says:

- When the download of an update fails, the plugin stays busy. The user cannot try again until the app starts again.
- An extension that was stopped because it keeps ending is started again by every event, although its page says that
  it is stopped.
- `1.0.0-beta.10` counts as older than `1.0.0-beta.9`, so a newer test version is not offered, and is refused as older
  when the user imports it.

## What Changes

- A refused update names its plugin, and that plugin is free again. The refusal does not touch other plugins.
- A stopped plugin gets no event until the user starts it again.
- Versions are compared by the rules of Semantic Versioning, also in their pre-release part.

## Out of scope

- The limit of three ends in ten minutes, and what the user does to start a plugin again.
- A plugin that is not resident and fails at every event for another reason than its files or its start.
- A second review that arrives while another one is open (see the design).
- Which versions a publisher may put in the update list.

## Impact

- `packages/engine`: `pluginwork.blood`, `pluginstate.blood` and their tests.
- `packages/plugin`: `manifest.blood` and its tests. The update of the app uses the same comparison
  (`packages/engine/updatework.blood`).
- `docs/plugins.md`: the order of versions, and events of a stopped plugin.
- No change of the database, the contract, the screens or the texts.
