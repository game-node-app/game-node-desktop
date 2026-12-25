# Proposal

## Why

The app promises that a plugin of the user gets only what the user allowed. Four gaps break that promise:

- Writing `save.dat` through the app destroys a file `save.dat.new` that the user has in the same folder.
- A plugin with the id `com.example` can read and write the shared data of `com.example.shelf` without asking.
- A plugin of somebody else can have the id `org.gamenode`, and so look like a part of the app.
- When the user takes the permission to find installed games from a store plugin, the app still asks it for the games.

## What Changes

- `files.write`, and the app's own files for a plugin, are written without a second name that can meet a file of the user.
- The kinds of data that a plugin has without asking are one level below its id. All other kinds must be in
  `scope.kinds`. **This can break** a plugin that uses deeper kinds of its own; it must name them.
- `org.gamenode` is reserved, like every id below it.
- A store plugin is asked for its games only with `library.discovery`. Without it, the store behaves like a stopped one.

## Out of scope

- A sandbox. A plugin is still a program of the user, and may write files without the app.
- New permissions, and the texts of the review.
- Moving or deleting shared data that a plugin wrote before.
- Ids that only look similar, such as `org.gamenode-tools`.

## Impact

- `packages/engine`: `services.blood`, `pluginstate.blood` and `plugin_tests.blood`.
- `packages/plugin`: `manifest.blood` and `plugin_tests.blood`.
- `docs/plugins.md`: kinds of data, the reserved id, and what `library.discovery` does.
- No change of the database, the contract, the screens or the texts.
