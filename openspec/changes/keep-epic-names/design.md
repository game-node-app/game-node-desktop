# Design

## Context

`storage.*` keeps files under `plugins/data/<plugin>/<sum of the GameNode account>/storage`: at most 256 values of 1 MiB.
The storage belongs to the GameNode account and not to the Epic account. The application does not clear it at a sign-out
from the store. `gn.plugin_host` stops a plugin that needs more than 300 seconds for one answer.

Epic has no public description of its servers, and nobody can test their limits.

## Decisions

### D1. Keep only what Epic really said

An answer is a name, or a clear "this is an add-on or a program": it has a main game, or it has categories and none is
`games`. An item that is missing in the answer, or has no category or no name, is not kept and is asked in the next sync.
To keep it as "no game" could hide a game for days.

### D2. Four to seven days, by namespace

Each answer has its own time. The namespace adds between zero and three days to four days. A name that Epic changed arrives
in the first sync after seven days at the latest. With the same age for all, each seventh day would be as slow as the first.
An answer from the future counts as old, because the clock was wrong. After more than seven days without a sync all names
are asked again.

### D3. Several values

One value holds about 8,000 names. They are `catalog-0`, `catalog-1` and so on. A smaller account later deletes the parts
that it does not need.

### D4. No account in the value, and the sign-out deletes it

Names are the same for everybody, so a second Epic account may use them. The list of them is still the library of a person:
each complete sync keeps only the items of the account that is connected now, and the sign-out deletes the names. A session
that expired does not delete them. A sign-out without an open session does not start the plugin, so the names then stay until
the next sync. The values `counters` and `names` (the names by launcher id, which the scan of installed games on Linux reads)
are older. They stay after a sign-out, as before.

### D5. Four at once

Epic could refuse many questions at the same time. Legendary, an open launcher, asks the same address 16 at once. Four makes
the first sync about four times shorter, and is the number that the GOG plugin uses. `rate_limited` and the other failures
stay as they were, and D6 makes them cheaper.

### D6. Save on the way

The names go to the storage after a failure, at the end, and every 20 seconds between: when the application stops a plugin,
the plugin cannot save any more. A failed sync still gives no list, because games that are missing in a list leave the library.

### D7. A broken file is no value

The application checks that a kept file is one JSON value. The SDK ignores a line that is not a message, so a broken file made
the plugin wait for 300 seconds. That could happen in a scan too, which reads `names`. The check is in the application, because it helps each plugin.

## Risks

- Four questions at once can be too many for Epic. Then the sync fails as `rate_limited`, and the next one needs fewer.
- An item that Epic never describes costs one question in each sync, as before.
