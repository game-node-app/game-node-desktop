# Design

## Context

A run (`Run`, `packages/library/account.blood:20`) handles its games one at a time: `ReadEntry`, then a write, then
`ReadEntry` again. The write sends the whole entry: status, collections, platforms and finish date
(`Api.write_entry`, `packages/account/api.blood:301-305`).

- `bulk` refuses only a run of the **same** kind (`account.blood:236`), and does so silently. A status run and a
  collection run on one game can interleave: both read `playing, [c1]`; the first writes `finished, [c1]`; the second
  writes `playing, [c1, c2]` (`account.blood:344-356`). An edit of one game and an undo can mix in the same way.
- The recap calls `SetStatus` and closes (`packages/engine/recap.blood:80-82`). `bulk` drops the change while a status
  run is active.
- `recap_place` asks `membership_of` (`recap.blood:183`), which also knows an entry that was read by itself
  (`account.blood:40-43`). `bulk` asks the account list, and only when `account_ready` (`account.blood:248`). Before
  the first complete read, the recap offers Save, `bulk` skips the game, and the recap closes. When the membership is
  still being checked, `recap_input` already keeps the recap open (`recap.blood:78`); that part is right.

## Goals / Non-Goals

**Goals:** the last wish of the user for each field wins; no accepted change disappears.

**Non-Goals:** more speed; merging two changes of one entry into one request.

## Decisions

### D1. One queue for all runs

`m.runs` is the queue. A new run goes to its end. It starts only when it is the first. `finish` takes a run out and
starts the next one that did not start. Because a run reads the entry only when its turn comes, it sees what the
run before wrote. The check for the same kind goes away; a second undo stays refused, because `last_created` is
empty by then.

Rejected: a lock for each game, with runs side by side. It is faster when a large add runs, but every end of an
item would have to wake other runs, and two runs over the same games could wait for each other. Rejected
too: sending only the changed field. The server takes whole entries.

### D2. A run without work ends at once

A bulk run where every game was skipped does not wait and ends immediately, as today. In the queue it would end in the
same step as the run before it, and replace its result in `bulk_run` before the window saw it.

### D3. Closing the dialog of a single add

`close_add` removes a single run (`account.blood:144`). If its write is already on the way, the next run could read
the entry before that write lands. So `close_add` removes the run only before its write. After that the run
goes on to its end like a hidden batch, and its notice tells the result. When a run is removed, the next one starts.
A single add whose write failed after its dialog closed tells the failure in its notice; with the dialog open, the
dialog shows the error as before. `finish` starts the next run only after it set the result of the run that ended, so
that a next run that ends at once does not come first.

### D4. Known means `membership_of`

`bulk` takes a game when `membership_of` says `InLibrary` with a status, and, for a collection, when the known entry is
not in it yet. The run reads the entry before it writes, so an old answer cannot do harm. The recap then
needs no new code: once nothing blocks it, its status is always taken. A failure after that is told by the present
notice of a bulk change.

Rejected: keeping the recap open until GameNode answered. The recap of the next session waits behind it, and the user
already gets the result as a notice.

## Risks / Trade-offs

- A status change waits while a large add runs. Its result comes later, but it is right.
- A write that times out can still reach the server after the read of the next run. This exists today and cannot be
  seen from here.
- A sign-out ends all waiting runs as failed (`stop_adding`). They end in one step, so only the last bulk result
  shows. `finish` must not start work for a run that `stop_adding` ends next; `network_block` prevents requests.
