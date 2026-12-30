# Offline

The app works without a connection. The database on the computer is what the screens show, and the network only
brings it up to date. This is the same on Windows and Linux.

## The rules

1. **Save first.** A change of the GameNode library is in the database before any request. The screen shows it at once,
   and it stays after the app is closed.
2. **A change is a wish, not a list of steps.** For each game the app keeps what the user wants: "Finished", "also in
   this collection", "4.5 stars". A second change of the same game joins the first one.
3. **The wish goes on top of the server's entry.** Before it sends, the app reads the entry that GameNode has now, puts the
   wish on it, and writes the result. A collection that was added on the website in the meantime stays. When both sides
   changed the same field, the change that is sent last wins.
4. **Sending twice does no harm.** The app compares the entry with the wish first. So an answer that was lost gives no
   second entry.
5. **No answer is not a refusal.** With no answer, or with 408, 425, 429 or 5xx, the change stays and is sent later. With a real
   refusal, the change goes away, the old value comes back, and the app tells the user.
6. **An account keeps its own changes.** They wait in the database for the account that made them, also while nobody is
   signed in. An expired sign-in deletes nothing.

## Many games at once

A status or a collection that the user sets for two or more games is one change for them all (`Change.bulk`). It goes
to GameNode in groups: one read for each 200 games and one write for each 1,000. GameNode does all of a write or
nothing, makes no entry in the feed for it and gives no XP.

- A change of one game goes by itself, with its feed entry and XP. This is also true for several of them that waited
  together, and for a game that also was part of a larger change.
- After a lost answer the app reads the entries again and writes only what is missing.
- When GameNode refuses a group, one game goes by itself. If GameNode refuses it too, the same change goes away for
  the others and the user is told. If not, the others go one at a time.
- A server without the routes (404) gets the games one at a time.
- Favorites have neither a feed entry nor XP, so two or more always go together.
- Adding many games still goes one at a time: GameNode has no route for it.

## Is GameNode there?

`packages/engine/connection.blood` answers this, from real requests. It does not use the network state of the operating
system, because a computer with a network can still be unable to reach GameNode.

- While all is well, nothing asks. There is no polling.
- A request without an answer is a doubt. One small question (the check of the session) settles it.
- Without an answer, the app is offline. It asks again after 5, 10, 20 seconds and so on, up to 5 minutes. Each computer
  waits a little differently, so that they do not all come back at one moment.
- It asks at once when the window opens or when the user selects "Try now".
- When GameNode answers, everything that waits is sent.

A start without a connection shows the last account and its library. The first good answer then checks the session.

## Questions that had no answer

Matching asks GameNode for 80 store ids at a time, at most 3 questions at once (`plan_lookups` in
`packages/library/machine.blood`).

- Each answer is kept and saved when it arrives. A question that fails loses only itself.
- After a failure nothing starts for 5, 10, 20 seconds and so on, up to 5 minutes, a little different on each computer. Then
  one question goes alone. With its answer the others go on.
- When GameNode is back after an offline time, the questions go on at once.
- GameNode can name a time to wait (`Retry-After`; 429 without one counts as a minute). Nothing comes before that time, not even a scan
  or a connection that is back.
- A question that GameNode refuses goes behind the others, and after 3 tries it waits for the next scan.
- While these questions run, covers have fewer places. Together they take at most 5 of the 6 workers for short jobs, so the
  actions of the user still find one.

The list of the account library has the same waits. It is always read as a whole: a part of it never replaces the saved
one.

## Where it is

| Part | File |
|---|---|
| The wish of a game, its join with the server's entry, the retries | `packages/library/outbox.blood` |
| The waits of a question without an answer | `Pause` in `packages/library/outbox.blood` |
| Changes of many games | `packages/library/group.blood` |
| The connection | `packages/engine/connection.blood` |
| Ratings | `packages/engine/rating.blood` |
| Tables `waiting_entry_changes`, `waiting_entry_collections`, `waiting_ratings` | `packages/store/schema.blood` |
| The chosen pictures | `packages/engine/pictures.blood`, `packages/engine/pictureswork.blood`, `packages/library/pictures.blood` |
| What an answer of the server means | `packages/account/api.blood` |
| What the screens see: `Snapshot.connection`, `DetailView.waiting`, `RatingView.waiting` | `packages/contract` |

Favorites, play time and matches had their own saved queues before; they now follow the same connection.

## The pictures that the user chose

A chosen cover or artwork and its file are on the computer, so they show without a connection, and nothing of them waits to be sent.

- The default artworks that were downloaded before show too. The app looks at the start which ones are here.
- The window "Game pictures" opens without a connection too. The default, the current choice and a picture from the computer still
  work; the other options need GameNode, and "Try again" asks once more.
- A new picture replaces the old one only when its file is there. A download that fails keeps the former choice.
- When the file of a choice is gone, for example after a copy of the database was restored, the default shows and the choice stays. A picture
  of IGDB is downloaded again when GameNode answers. A picture from the computer comes back only when the user chooses it again.

## What still needs a connection

- Signing in, and connecting a store.
- Matching a game for the first time.
- Seeing the other covers and artworks of a game.
- Making a collection: its id comes from the server.
- Sending captures, which can be large and which the user starts by hand.
- Undoing an addition that GameNode already has.

## Adding a new kind of change

Save it in a table with the account in its key, show it on top of the last known value, and send it only when
`gamenode(c)` is true. Tell `.Unavailable` from a refusal. Add it to the count in `link_view`, and add tests for: a restart
while it waits, a refusal, and a lost answer.

## References

- [Android: build an offline-first app](https://developer.android.com/topic/architecture/data-layer/offline-first): the
  local database as the source of truth, saved writes, longer waits between tries.
- [Replicache: how it works](https://doc.replicache.dev/concepts/how-it-works): waiting changes that are put on the new
  state of the server.
- [Heroic Games Launcher](https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher), `src/backend/online_monitor.ts`: a
  game launcher that watches its connection, with a saved queue of play time.
- [Ink & Switch: local-first software](https://www.inkandswitch.com/local-first/): the ideals. GameNode Desktop is
  offline-first, not local-first: the server stays the place where the devices of a user meet.
