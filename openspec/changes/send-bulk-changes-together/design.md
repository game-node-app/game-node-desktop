# Design

## Context

`POST collections-entries/own` reads up to 200 entries by game. `POST collections-entries/bulk` changes up to 1,000
entries by their ids in one transaction. Its actions are a difference (a status, collections to add and to remove, a
favorite), it ignores ids that it does not know, and it changes nothing that fits already.

## Decisions

### D1. The mark is on the change, not on the run

`Change.bulk` is set when one action of the user takes two or more library games. A run sends the marked changes
in groups and all others one at a time. So the mark also decides after a wait and after a restart, when all waiting
changes are in one late run. A group can have one game, so that the last of 1,001 games is not the only one in the feed.

When two wishes for one game are joined, the change is bulk only if both are. A wish for a single game must not lose
its feed entry because the game was also part of a larger change.

Rejected: a group whenever many changes wait. It is faster after a long time offline, but it takes away the feed
entries and the XP of changes that the user made one by one.

### D2. Read, then write, without another read

The read gives the ids and shows what is gone or done already. The write is all or nothing, so its answer is enough to
know the entries. The single route reads again because it writes the whole entry.

### D3. A refusal

The server refuses a group because of its action, for example a collection that was deleted. A proxy can also refuse it
because of its size. So one game goes by itself next. When it is refused too, the same change goes away for the other
games of the run. When it is taken, the others follow one at a time.

### D4. No answer

The group and the rest of the run wait. The next try reads the entries again, so a group that was done is not
written twice.

### D5. Favorites

A favorite has no feed entry and no XP on either route, so every two or more go together, one group at a time. A
game that is not in the library, or was refused, waits for the next sync or the next change of it.

## Risks / Trade-offs

- The single route gives an entry the default status of one of its collections. The group route does not. The status that
  the user chose, or had, stays, as `desktop-account-library` asks.
- Another program can remove an entry between the read and the write. The app then shows it until the next sync.
