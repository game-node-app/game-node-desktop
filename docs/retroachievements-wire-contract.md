# RetroAchievements wire contract

The app recognises emulated games and shows their achievements without an API key: GameNode asks RetroAchievements. This
document records the two requests. Both need a sign-in to GameNode. The server code is in
`src/sync/retroachievements/desktop` of `game-node-server`.

## Table of a console

`GET /v1/retroachievements/consoles/{consoleId}/hashes`, with the console id of RetroAchievements.

```json
{ "games": [{ "id": 319, "title": "Chrono Trigger", "hashes": ["a2bc447961e52fd2227baed164f729dc"] }] }
```

- `hashes` are MD5 in lower case, made with the rules of rcheevos. Games without achievements and subsets are left out.
- The answer has an `ETag`. The app sends it back in `If-None-Match`, and 304 means that its table is still right.
- The server reads a table from RetroAchievements at most once a day. When that fails, it gives the older one.

The app compares the hashes on the computer. It never sends a hash, a file name or a list of files.

## Progress of a game

`GET /v1/retroachievements/games/{gameId}/progress`, with the game id of the table.

```json
{
  "account": { "id": "01ARZ3NDEKTSV4RRFFQ69G5FAV", "name": "Player" },
  "achievements": [
    {
      "id": "9",
      "name": "That's a Rare One",
      "description": "Collect the first item",
      "points": 5,
      "iconUrl": "https://media.retroachievements.org/Badge/00136.png",
      "globalPercentage": 42.5,
      "unlockedAt": "2026-12-20T22:10:00.000Z"
    }
  ]
}
```

- `account.id` is stable and `account.name` can change. Lists that were saved for another id are deleted.
- `unlockedAt` is `null` for a locked achievement. Casual and hardcore unlocks are not told apart.
- `achievements` is empty for a game without achievements.
- The same question within a minute gets the same answer.

## Other answers

| Answer | Meaning |
| --- | --- |
| 401 | The session ended; the app checks the sign-in |
| 404 | The server does not know this console or this game |
| 409 with `"code": "not_connected"` | The GameNode account has no RetroAchievements connection |
| 429 with `Retry-After` in seconds | The queue to RetroAchievements is full; the app waits at least that long |
| 503 | RetroAchievements does not answer |

After each answer that is not 200, 304 or 409, the app keeps what it has and tries again later.
