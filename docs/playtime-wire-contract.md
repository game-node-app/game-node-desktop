# Measured play time wire contract

The desktop app measures the play time of games whose store has no play time counter: DRM-free games, emulated
games, packages of a Linux distribution, and games of community plugins. This document records how the app sends these totals to
GameNode, and how it reads those of the other computers of the account. The totals of stores with a counter use
`POST /v1/playtime` and are not part of this contract. A game with the field `local_only`
([plugins.md](plugins.md)) is not part of it either.

`packages/account/playtime.blood` has the requests, `packages/engine/measured.blood` has the rules.

## Send

`PUT /v1/playtime/desktop`, signed in, with 1 to 100 counters. The keys in one request are unique.

```json
{
  "deviceId": "3f1c5a0e9b7d4c2f8a6e1b0d9c8f7a65",
  "counters": [
    {
      "key": "9b2d…64 hexadecimal digits",
      "gameId": 1942,
      "platformId": 6,
      "totalPlaytimeSeconds": 5400,
      "firstPlayedDate": "2025-11-15T12:00:00.000Z",
      "lastPlayedDate": "2025-11-16T20:30:00.000Z"
    }
  ]
}
```

- `deviceId` (`[a-z0-9_-]{8,64}`) names a data folder. It is random, and the app makes it once in its database. It
  is not the name of the computer or an id of its hardware. A copy of the data folder on another computer has the
  same id, so the two computers then overwrite each other's totals. The app does not look for this.
- `key` (`[a-z0-9_-]{1,64}`) names a library entry of that data folder: the SHA-256 of the device id and the key of
  the entry, in hexadecimal. It tells neither the store nor the game.
- `platformId` is the console of an emulated game (`packages/emulation/consoles.json`), and 6, PC, for every other
  game. The console can change when the user gives another one to the folder; the same `key` then moves the time.
- `totalPlaytimeSeconds` (0 to 2147483647) is the sum of all ended sessions, not a difference. The same request can
  come again without harm. A lower total corrects, another `gameId` moves the time, and 0 withdraws the counter.
- The dates are the start of the first session and the end of the last one, or `null`.

Counters that a request does not name stay as they are.

The answer is 200 with one result for each counter, in the order of the request:

```json
{ "results": [{ "key": "9b2d…", "status": "accepted" }] }
```

`status` is `accepted`, `unknown_game` or `unknown_platform`. A withdrawal is always accepted. After the other two,
the server keeps what it had for the key.

## Read

`GET /v1/playtime/desktop`, signed in, answers with the counters of all computers of the user:

```json
{ "counters": [{ "deviceId": "…", "key": "…", "gameId": 1942, "platformId": 6, "totalPlaytimeSeconds": 5400, "firstPlayedDate": null, "lastPlayedDate": null }] }
```

The app leaves out its own `deviceId`, and never sends the time of other computers.

## Time that RetroAchievements measured too

A user can have a RetroAchievements connection on GameNode, which imports a total for the same game and console. The
server counts only the larger one of the two totals. It settles this when it writes a total, so every list, summary and
profile is right without a rule of its own. The app sends the time of every emulated game and does not look whether a
connection exists. Time on two consoles is time of two games, and both count.

## Other answers

| Answer | The app |
| --- | --- |
| 404, 405 | An older server. The time stays on the computer without an error, and the app asks again after a day or with "Sync now" |
| 401 | The session ended; the app checks the sign-in |
| 400, 413, 422 | Shows that the sync has a problem, and tries again after a day or with "Sync now" |
| Anything else, no answer, or JSON that does not fit | Tries again after five minutes |

The app reads before it sends: after the sign-in, once a day and with "Sync now". So an older server gets one small
request a day and no play time.

## After a restore

The user can go back to a copy of the database (`packages/store/copies.blood`). Its device id stays the same: a
copy from before migration 6 has none and gets the present one. But
GameNode can have newer totals than the copy. The restore marks the database (`device.restored`) and takes the
confirmation from all rows, so the app sends every total again. At each read, the app also looks at the counters of
its own device: it withdraws those that the database does not know, because their sessions are gone. A database that
was never restored does not do this. A start with empty data gets a new device id; the old totals stay on the profile
and count as those of another computer.

## What stays on the computer

Single sessions, paths, names of programs and the name of the store. Turning the sync off stops the requests and does
not withdraw what is on the profile.
