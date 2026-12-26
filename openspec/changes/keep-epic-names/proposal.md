# Proposal

## Why

Epic Games tells the names of games one namespace at a time, and most games have a namespace of their own. The plugin
asked for all names again, one after the other, in each sync of the account: at the start of the application, every
30 minutes and with Sync now. With 400 games and 50 ms for each answer that is more than 20 seconds each time, and the
answers are nearly always the same. A very large account could pass the five minutes that the application waits, and then
each sync failed.

## What Changes

- The Epic plugin keeps what Epic said of each item in its private storage, and asks only for what it does not have.
- Each answer is good for four to seven days. The namespace of the item gives the exact time, so the names do not all
  expire in one sync.
- At most four questions run at the same time.
- Names that arrived before a failure stay, so that the next sync goes on from there. The sync itself still fails.
- The application gives a kept value that is not whole JSON as no value. Until now such a file made its answer
  unreadable, and the plugin waited until the application stopped it.

## Out of scope

- The list of the owned games and the play time. They are asked in each sync, as before.
- The names of GOG, which come 50 in one question.

## Impact

- `packages/plugin_epic`: `names.blood` is new; `web.blood`, `main.blood` and the reason of a permission change.
- `packages/engine/services.blood`: `storage.get`.
- No change to the protocol, the screens, the texts or the database.
