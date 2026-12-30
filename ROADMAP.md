# Roadmap

What GameNode Desktop could do next, and why. This is a list of features, not of bug fixes, and not a promise: there are no
dates, and the order can change. Reviewed on 2026-12-30, after 0.11.0 (Big Picture and MangoHud).

**Size** compares the items with each other: **S** is one small change, **M** is a normal feature, **L** is as large as cloud
saves or Big Picture. **Demand** gives the 👍 of open requests in other launchers on the review date.

## Where we stand

| Others are ahead in | Who | GameNode today |
|---|---|---|
| Number of stores | Playnite has Amazon, Battle.net, Humble, itch.io, Rockstar and Ubisoft [as its own libraries][pn-lib], and EA as an add-on. [Heroic 3.0 beta][heroic] adds Steam, itch.io and Humble | Windows: Steam, Epic, GOG, Xbox. Linux: Steam, Epic, Heroic, Lutris, packages |
| Play from the Steam interface | Heroic adds its games to Steam | No shortcut or address for one game |
| Achievements | Other launchers show them inside the game, and for more stores | Steam, GOG and RetroAchievements, in the app |
| Friends | Other launchers have friends, chat and leaderboards | GameNode has profiles and follows, but the app does not show them |
| Install from the app | Heroic downloads, updates and repairs games | The store does it, and [this stays so](#not-planned) |

What we must protect, because few others have it together: Windows **and** Linux, low memory use, saves in the user's own
cloud, no necessary account, no telemetry, and Insights.

The market moves on the same ground. GOG plans [a new Galaxy with Linux support in 2027][gog], Playnite plans Linux
[after version 11][pn-linux], and the Steam Machine brings more players to SteamOS.

## Now

### 1. More stores on Windows · M for each group

Installed games of **Ubisoft Connect, EA app, Battle.net, Amazon Games and itch.io**, with Play, Install and measured play time.

- **Why**: "all your PC games" is our first sentence, and these games are missing. It is the largest gap for a new user.
- **We have**: the plugin system. A store without a sign-in needs a scan and addresses, like Xbox today.
- **First version**: installed games only, one store in each pull request, Ubisoft and EA first. Owned games come later.

### 2. Start one game from anywhere, and Add to Steam · M

An address and a command that start one game. With them: **Add to Steam** with cover and artwork, a shortcut on the
desktop, and games in the jump list of Windows.

- **Why**: on a Steam Deck or Steam Machine, Game Mode is the home screen. A DRM-free or emulated game that is not there needs
  the desktop first. Heroic has the function, and users of another
  launcher asked for a similar one (7).
- **We have**: Proton starts, artwork for each game and safe edits of Steam's files (MangoHud).
- **Take care**: Steam must be closed for the change, play time must not count twice, and an address from a web page must not
  start a program that the user did not approve.

### 3. Play queue · M

An ordered list, **Up next**, on Home and in Big Picture. Each game shows how long it needs *at the pace of this user*, and the
queue says when it could end. When a game is finished, the app offers the next one.

- **Why**: we answer "what do I play now?" with a draw. A queue answers "what do I play after this?". It joins three
  things that we already have and that others spread over add-ons.
- **We have**: time to finish, pace and backlog in Insights, status and rating in the recap.
- **First version**: a local order. Later, sync with a GameNode collection.

### 4. Filters by genre and players, and own tags · M

Filter and group by genre, **single player, co-op, local or online multiplayer**, and by tags that the user writes.

- **Why**: "which co-op game do we both have installed?" has no answer today; there are only four moods. Demand: Heroic
  [#1441][he-1441] (19) and [#2968][he-2968] (17), Playnite [#2538][pn-2538] (18).
- **We have**: the app already asks GameNode for genres, and the server knows the game modes.
- **First version**: genre and players as facets, also for saved views. Then tags, on this computer.

## Next

### 5. The same library on all your computers · L

DRM-free games, tags, queue, saved views, notes, chosen pictures and play sessions go through the **user's own cloud**, like
the saves.

- **Why**: a person with a PC and a handheld sets everything up twice. Demand: Playnite [#108][pn-108] (22, open since 2017).
- **We have**: the Google Drive connection, device identity and a good history of conflicts.
- **Take care**: paths are different on each computer, so a game arrives as "not installed here". Merge records; never replace
  the whole database.

### 6. Saves in a folder that you choose · M

A NAS, Syncthing, or the folder of OneDrive, Dropbox or Nextcloud as the place of the save copies, next to Google Drive.

- **Why**: one folder gives many clouds, without a new sign-in for each one, and also serves people who do not use Google.
- **Take care**: another program moves the files, so a half-arrived copy must not count as complete.
- Do this before item 5, so that the library sync works with both.

### 7. Achievements of Epic and Xbox, and a notice when you unlock one · M + M

- **First**: the lists of Epic (we already have the sign-in) and then Xbox (needs a new one).
- **Then**: a system notification during play, for stores that can tell us in time. No code goes into the game, so there
  is no risk with anti-cheat. The notice may not show over exclusive fullscreen.
- **Why**: achievements also feed Recap, Summary and Insights, so each new store makes four screens better.

### 8. Friends and "playing now" · L, with server work

Home shows what the people you follow play now and finished lately. The page of a game shows which of them have it. An option
sends the current game to **Discord** (S, without the server; it can come first).

- **Why**: this is what GameNode has and other local launchers do not: a real community behind the app. It also gives a reason to sign in.
- **We have**: follows and an activity feed on the server. Presence there reads only Steam, and only for supporters. The app
  knows the running game of every store and emulator, so it can do better.
- **Take care**: off by default, a choice of who sees it, and hidden games never leave the computer. Update `docs/privacy.md`.

### 9. "Will it run on Linux?" · S

The ProtonDB rating and the anti-cheat status in the details, as a filter, and before a large install.

- **Why**: it is the first question for a Windows game on Linux. Heroic shows both.
- **Take care**: ask by Steam id, keep the answer, and check the terms of use of each source.

### 10. Start profiles · M

For each game: gamescope (resolution, upscaling, HDR) on Linux; resolution, refresh rate and HDR of the display on Windows; and a
command before and after the game. A default profile for "TV" and "handheld".

- **Why**: it completes MangoHud, Proton and Big Picture. On a TV, the wrong resolution is the first problem.
- **We have**: `launch.get` and `launch.set` in the Steam, Heroic and Lutris plugins, made for more than MangoHud.
- **Take care**: always restore the display, also after a crash. Commands run only when the user wrote them on this computer.

## Later

| Feature | Size | Why, and what it waits for |
|---|---|---|
| **GameNode overlay** | L | Our own statistics over the game: time of the session, time to finish, achievements, the next game of the queue and notes. Off by default and chosen for each game, because of anti-cheat. First study the ways without code inside the game: MangoHud on Linux, a window above a borderless game on Windows. Comes after the notices of item 7 |
| **Performance in the diary** | L | FPS of each session from MangoHud logs: "better since the new Proton?" On Windows, the add-on GameActivity does it for Playnite. Issue [#16][gn-16] asks for it. Linux first |
| **Plugin catalogue in the app** | M | Find and install plugins without a file. Playnite lives from its add-ons. Waits for some good community plugins (issue [#15][gn-15]) |
| **Captures everywhere** | M | Choose a screenshot folder on Linux, and show video clips of Steam and other recorders in the diary. We do not make a recorder |
| **More game tools** | M | ReShade and similar tools with the same safe install and removal. Not a general mod manager |
| **Emulators: save states and settings** | M | Copies of save states and options for each game. Sync only between equal versions of the emulator |
| **Storage by disk** | M | Free space of each disk, and archive a DRM-free game with its saves. Extends *Free up space* |
| **Releases of planned games** | S | A notice when a game with the status Planned comes out. The server has a release calendar |
| **Play from another computer** | L | Wake the PC and stream with Sunshine and Moonlight. First version: only export the library to Sunshine |

## Not planned

- **Downloads, updates and repairs of store games.** This is the responsibility of the stores and their launchers. GameNode finds
  the games, starts them and opens the store to install them.
- **A catalogue page, a shop or deals in the desktop app.** To discover games there is [gamenode.app](https://gamenode.app). We removed
  *Explore GameNode* from the desktop in 0.10.
- **A second mobile app.** GameNode already has a site and an app; functions for the phone belong there.
- **A light theme or free themes.** The app is dark by design ([DESIGN.md](DESIGN.md)).

## How to use this list

Before work starts, an item gets a proposal in `openspec/changes` with its limits. An item leaves this page when it is
released. To ask for something, or to vote, use the [issues](https://github.com/game-node-app/game-node-desktop/issues).

[pn-lib]: https://github.com/JosefNemec/PlayniteExtensions/tree/master/source/Libraries
[pn-linux]: https://www.gamingonlinux.com/2025/11/playnite-may-get-a-linux-version-during-2026-as-the-creator-plans-a-move-to-linux
[pn-108]: https://github.com/JosefNemec/Playnite/issues/108
[pn-2538]: https://github.com/JosefNemec/Playnite/issues/2538
[heroic]: https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/releases
[he-1441]: https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/issues/1441
[he-2968]: https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/issues/2968
[gog]: https://www.gamingonlinux.com/2026/11/a-new-gog-galaxy-is-coming-in-2027-with-full-linux-support/
[gn-15]: https://github.com/game-node-app/game-node-desktop/issues/15
[gn-16]: https://github.com/game-node-app/game-node-desktop/issues/16
