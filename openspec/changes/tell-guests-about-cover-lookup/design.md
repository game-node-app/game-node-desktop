# Design

## Context

What the app asks GameNode without an account, from `packages/account/api.blood` and its callers:

| Question | What it sends | What for |
|---|---|---|
| `search/games` | The title of a game, or the text of a search by the user | To know which game it is |
| `game/repository` | GameNode numbers of games found before | Genres and themes |
| `playtime/ttb` | The same numbers | Length of the games |
| `game/repository/<number>` | One number | The large picture |

The cover itself comes from `images.igdb.com`. Collections, ratings, play time, favourites, captures and the lookup by store id need an account; the engine test "the app works without an account…" checks that several of them are not asked.

## Decisions

### D1. The words

| Place | English | Portuguese |
|---|---|---|
| `auth.guestNote`, sign-in page | Your library and your play time stay on this PC. If you sign in later, they go to your account. To find covers and details, the app sends the titles of your games to GameNode. | Sua biblioteca e seu tempo de jogo ficam neste PC. Se você entrar depois, eles vão para a sua conta. Para buscar capas e informações, o app envia os títulos dos seus jogos ao GameNode. |
| New text, settings without an account | Without an account, only the titles of your games are sent to GameNode, to find covers, genres and lengths. | Sem uma conta, só os títulos dos seus jogos são enviados ao GameNode, para buscar capas, gêneros e duração. |

The text names the titles and not only "covers", because the titles are what leaves the computer.

### D2. The place in the settings

The line stands below the sign-in buttons of the account card. The part "What is synced" stays, because it is about an account.

## Risks / Trade-offs

- **The note of the sign-in page gets longer.** It wraps in the present column; the check at the smallest window size is a task.
