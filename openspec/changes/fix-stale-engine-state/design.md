# Design

## Context

**Settings.** `preference` (`packages/engine/core.blood:435-461`) changes the settings in memory, sends a write of all
settings and, for the two preferences of the start, an `Autostart` job. Both carry `before`, a copy of **all** settings
from before the change. When one fails, `SettingFailed(before)` puts that copy back (`core.blood:171`):

- After a failed `Autostart` (`packages/engine/work.blood:94`) the write of the new value has worked, and nothing writes
  the old one. The value stays wrong in the database until some other settings write.
- Every preference changed after `before` goes back, and the place of the window too.
- After a failed write, a later write of all settings may have saved the value. Memory and data then differ.
- The rows and the name of the DRM-free store do not follow a list of shared games or a language that goes back.

**Library.** `reconcile_scope` (`packages/library/saved_views.blood:38`) leaves a collection that is gone, but only
`cache_loaded` calls it (`packages/library/machine.blood:445`). `account_synced` replaces the collections
(`machine.blood:657`) and does not.

**Achievements.** `AchStore.queued` maps a game to its position in `queue`. `ach_refresh`
(`packages/engine/achievements.blood:317-325`) takes elements out and does not renew the map. `ach_next` renews it, but
returns before that while a read is running or the store is not connected. Until then `ach_want` (`:89-90`) compares
with, and writes over, the element of another game.

`ach_now` (`:106-113`) also skips the map, but it only adds at the end, so no position moves. The missing entry
can only cause a second question for the same game, which `ach_next` puts together. It is **not** a defect. Adding the
entry would even do harm: it would hide the later question that `ach_exited` left on purpose.

## Goals / Non-Goals

**Goals:** memory, database and system agree after a failure; one failure touches one value.

**Non-Goals:** writing single preferences; a general way to undo.

## Decisions

### D1. A failure names one preference

`SettingFailed` carries `tried` and `undo`, two values of `AppPreferencePatch`. `before` goes away from
`StoreJob.Settings` and `Job.Autostart`; the check at the start still wants no answer. The `match` of `preference`
becomes `patched(preferences, patch)`, and `undo_of(preferences, patch)` gives the same patch with the old value.

On a failure the core does this:

1. If `patched(now, tried)` is not equal to `now`, the user has chosen another value since. Nothing goes back.
2. Otherwise it applies `undo`, runs the same follow-up as `preference` (language, shared games, rows), and
   sends a plain `.Write` of all settings.
3. For the two preferences of the start it sends an `Autostart` job without an answer, so that the entry of Windows
   fits also when only the database failed.
4. It adds one to `preference_errors`, as today.

The write and the job of a correction ask for no answer. Otherwise a computer that refuses everything would switch
between two values for ever.

Rejected: writing the preference only after `Autostart` worked. The switch would wait for a worker, and the
specification asks for an immediate change. Rejected too: comparing three whole settings. It needs the same `match` and
hides which value failed.

### D2. Only the collection part runs after a read

The collection case of `reconcile_scope` becomes `leave_gone_collection`, and `account_synced` calls it after the new
collections are in place. A failed read returns earlier, so it never closes a collection. The rest of
`reconcile_scope` is for the saved layout at the start: it compares and may drop the active view, which a read of the
account must not do.

### D3. The map is renewed where elements leave

A function `ach_requeue(store, list)` sets the queue and builds the map from it. `ach_next` and `ach_refresh` use it.

Rejected: removing the map and searching the queue. An import asks for thousands of games at once, and the map is
what keeps that fast.

## Risks / Trade-offs

- If the database refuses the correction too, the old value is in memory only. The notice for saved data tells the
  user already.
- A user who has a collection open sees the list change to All games without a click. The collection is gone from the
  side bar at the same moment.
