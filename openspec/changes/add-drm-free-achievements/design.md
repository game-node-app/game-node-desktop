# Design

## Context

See proposal.md for the reason. The present state that shapes the approach:

- The cache in `packages/engine/achievements.blood` has one `AchStore` for each store account. `ach_next` needs a
  connected session, so a DRM-free game (provider `manual`) cannot use that way.
- Emulated games are already a source without a plugin and without a session: `packages/engine/progress.blood` fills the
  same cache. The difference is made with about a dozen tests of `store == EMULATED`.
- A provider plugin answers only for the games of its own store. The `manual` provider is a part of the app.
- An official plugin runs without a GameNode account (`active` in `packages/engine/pluginstate.blood`).
- `Registration` (`packages/contract/local.blood`) has the folder and the program of a game, and `prefix_of`
  (`packages/engine/protonwork.blood`) its prefix.
- `Api.lookup` asks GameNode for the game of a store id. The other direction exists on the server and is public:
  `GET game/repository/{id}/external-stores` gives `category` and `uid` for each store. It answers 404 when a game has none.
- The list of save folders also has store ids, and `catalog_ids` (`packages/engine/manifest.blood`) turns them into
  GameNode's store numbers.
- Steam publishes the list of a game without a sign-in: `IPlayerService/GetGameAchievements/v1` gives the code, name,
  description, icons, hidden flag and rarity in the asked language. Checked on 2026-12-30 with three ids; an unknown id
  gives an empty `response` with status 200. The present plugin uses another call, which refuses a request without a key.
- `achievement_games` has `CHECK (unlocked BETWEEN 0 AND total)`, and `progress_index` counts a game as complete when both
  are equal. A list of only unlocked rows would therefore look complete.

## Goals / Non-Goals

**Goals:**

- No layout, folder name or store name in the engine, the contract or the screens.
- The usual read of a game with no achievements costs some file checks, one bounded search and, for a matched game, at most
  one small question to GameNode for each run of the app. No store is asked.
- One path for the cache, the database, the dialog, the diary, the recap, the summary and Insights.

**Non-Goals:**

- A general way for plugins of others to add achievements.
- Support of every layout in the first version. A new one must be cheap to add.

## Decisions

### D1. An official extension reads the files

`packages/plugin_local_achievements` is an extension, `org.gamenode.plugin.local-achievements`, for Windows and Linux.
It has the permission `achievements.local` (official, extension only) and `native_access: ["files"]`. The app opens it for
a batch and closes it after the answers, as it does with a store.

- *In the engine*: less code, but the engine would know the layouts, and it would parse files from outside in the process
  of the app.
- *In a provider*: the `manual` provider is not a plugin, and a second provider for the same games would own no entry.
- *A new kind of plugin*: manifest, review and settings would all change for one plugin.

### D2. The question and the answer

```text
achievements.local
  → id, root, executable, places { name: path }, ids [{ category, uid }], locale, last [path]
  ← known, category, uid (also when no file was found), complete, files [path],
    places [path], achievements [Achievement]
```

`Achievement` is the type of the store answer. `name` is the code when the files have no name. `places` has the folders by
role: roaming data, local data, documents, public documents, program data, and the data folder of a Linux user. The app fills
them, because it knows the redirected folders of Windows and the prefix on Linux; in a prefix they are below `drive_c`. The
plugin therefore has one way for both systems. A native Linux game gets only the Linux places.

`places` has every folder or file where this game may keep achievements, at most 128, also when nothing is there yet (D10).

`last` holds the files of the last answer. The engine keeps them in memory only. The plugin always checks the known places,
and skips the search of the game folder when `last` still has a readable file there.

### D3. How a file is found

1. Collect ids: `steam_appid.txt` and similar settings files near the program, then the given ids in their order.
   A settings file there can also give another name or place for the files. It is followed only to a place inside the game folder
   or below a known place.
2. For each id, check the table of places. A row is data: role of the place, path below it with `{id}`, and nothing about
   the layout. This is a fixed, small number of checks.
3. Search the game folder by file name, breadth first: at most 5 levels, 1,000 folders and 2 seconds. Links are not
   followed. The root of a disk, a home folder and system folders are never searched.
4. Recognise each file by its content (D4), and join the results of the first id that has files with those of the game folder.

When a file of the game folder lies below a folder that is only digits, and these are not one of the ids, it is not used.

*A scan of the user folders for any achievement file* was rejected: it is slow, and a file without an id cannot be given to
a game.

### D4. Layouts are readers with a test of the content

A reader takes bytes and gives rows, or says that the layout is not its own. The first readers are:

| Layout | Rows |
|---|---|
| JSON object by code | unlocked flag and time |
| JSON list | code, unlocked flag, time, and optionally name, description, hidden, icons |
| INI with one section for each achievement | flag and time under several common key names |
| INI with one list of codes | value with the flag, or the flag and the time, also in braces |
| INI with hexadecimal numbers, or with a list of flags and one of times | flag and time |
| Table of bytes with the CRC-32 of each code | flag and time; the code comes from a list |
| JSON with a time and no flag, and plain lines | only in a known place |

A file of at most 4 MiB is read, as UTF-8 or UTF-16 with a mark. Times are seconds; 0, times before 2000 and times in the
future mean "no time". A definition list beside the program (the JSON list with names) makes the answer `complete`. A layout
without a real sample is *not confirmed*.

**Provenance.** No game has to be played for this. The layouts come from public documentation, first of all from the projects that
write the files: the JSON object, its places on Windows and Linux, the settings that move it and the definition list are
described in the [guide](https://github.com/Detanup01/gbe_fork/blob/HEAD/post_build/README.release.md) and the example files of
an open-source layer (LGPL-3.0). INI layouts and their places have public descriptions too. Task 1.1 notes the source of each one.
Readers, places and samples are our own work. The license of this repository is GPL-3.0, so code with another license may not fit
it, and none is copied.

A layout with a public description but without a file made by a real program is marked *not confirmed* in the table of 1.1, and the
release note does not claim it.

### D5. The full list comes from the store plugin

The app, not the extension, asks for names. When an answer has rows and has an id, the worker looks for the
provider whose manifest has that `category` and `achievements.read`, and asks it `achievements.list { id, locale }`. The Steam
plugin answers from its public list. GOG and others answer `unsupported` for now.

- *The extension asks the store itself*: it would hold the address and the icon hosts of a store a second time.
- *The connected session of the user*: not necessary, and it would fail for a user without that store.

The worker joins by code. The code is compared exactly, then without case when this gives one row only. Rows of the list
give text, icons, rarity and order; the files give the flag and the time. A code that the list does not have is left out, so
that the total stays the one of the store. If no code fits, the list belongs to another game: it is dropped, and the answer
stays without a total.

An answer that is `complete` is the reserve: the files of a real game had names but no icons. Its rows are used when the store
gives no list, or one without a code that is unlocked. So a DRM-free game looks like a game of the store when both are known.

The saved rows are the cache of the list. The store is asked again after seven days, after a change of the language, or once a
day while a code is missing.

### D6. The ids of GameNode

`packages/account` gets `Api.store_ids(game_id)` for `external-stores`; 404 is an empty list. The first question to the
plugin has no ids, so only those of the game folder count. When the answer names no id, the worker asks a
second time with the ids of GameNode, if the game has a match, followed by those of the save list. It does this also when the
first answer had files, because only an id brings the names from a store. This keeps the order of the spec and saves a request for each game whose folder has an id. GameNode's answer is kept in memory for the run of the
app, and a failure only leaves the ids of the save list.

The server gives one id for each store. When a game has several there, the first question or the game folder must find the
right one. This limit is accepted.

### D7. A kind of source instead of more special cases

`AchStore` gets `source: AchSource { Store, Progress, Local }`. The tests of `store == EMULATED` in the engine become a
`match` on it. `Local` uses the queue with its levels and limits, and needs no session. The owner is the open library, also the
one of a guest.

- `ach_offered` is true for a `manual` entry only when the cache has a `Ready` summary.
- The delay after the end of a game is 2 seconds; there is no server that is late. The recap uses the same question.
- The pass after the start asks for at most 5 games in a batch, and only for games that are available.
- `.None` and `.Failed` keep a `Ready` summary of this source, and a stored unlock wins over a locked row.
- Insights, the summary and the diary take the owner of this source as they take the one of emulated games.

### D8. The database

One migration adds to `achievement_games`:

- `complete INTEGER NOT NULL DEFAULT 1 CHECK (complete IN (0, 1))`
- `list_store TEXT`: the store that gave the list, for the hosts of its icons
- `list_read_at INTEGER`

`total` stays equal to `unlocked` when `complete` is 0, so the present check holds. `ach_count` gives nothing for such a game,
which keeps it out of the progress filters, the orders and the count of completed games. `AchievementSummary` and
`AchievementListView` get `complete`, true by default. The rows of a removed game go with it, in the same write.

A new table `local_achievement_places (game_id, position, path)` keeps the `places` of a DRM-free game for D10. The daily copies of the
app's data hold the whole database, so the read achievements are in them without more work. Those copies stay on this computer.

### D9. The screens

Without a total, the section and the dialog show the unlocked count, no bar, no percentage and no filters. The line about the
last read says "from the files of the game". There is no store page and no message about a connection. Everything uses the
present controls.

### D10. Achievement files in the copies of the saves

`write_rules` (`packages/engine/savework.blood`) makes the rules for the backup program at each run from the save profile. For a
DRM-free game it adds the `places` as rules: a folder takes everything in it. A program that answers in place of a store also takes the
saves that go through its cloud functions, so its folder of the game has both. The engine knows no name of such a program. They pass the same check for safe places as the other rules. The profile, its
hash and its definition do not change, so no waiting job and no choice of the user is lost. The backup program ignores a path that
does not exist.

All possible places are in the rules, not only the ones that were found. After a file was found for an id, only the folders of that id stay. A restore from the cloud refuses a version when one path has
no safe place in the rules of this computer. A new computer has no achievement file yet, and a rule only for found files would make it
refuse the saves too. When a game has no stored `places`, the plan of a restore waits for one read of the game.

An older app does not know these places and would refuse the saves with a message that does not help. A version with at least one
file in these places therefore gets a record of form 2, which an older app leaves alone with the hint to update. Other versions keep form 1,
and this app reads both.

A rule for the folder of a store (`<root>`) has no meaning for a DRM-free game. With a safe place it is skipped, so the game can still get a
profile. A game without a profile is looked at again when its places become known.

A place whose name cannot be computed on another computer is read but not copied: a version with it would be refused there.

- *The rows of the database in the copy*: they would come to another computer, but the game itself would not know its unlocks there.
- *A separate copy for achievements*: a second history that the user must understand and restore.

## Risks / Trade-offs

- [No real game was tested before the release] → Samples come from the documentation and from a small program of ours (task 1.2). The
  first release says that the function is new and asks for reports. *Report a problem* tells the layout that was found, without paths.
- [An older app on a second computer does not get new versions of the saves] → It says that an update is necessary, and both sides keep
  their saves.


- [Many DRM-free games record nothing, so the user sees no change] → No section is shown for them, and the texts
  do not promise achievements for every game.
- [A local file can be edited, so the numbers prove nothing] → They never reach the profile.
- [A wrong match gives the id of another game] → The ids of the game folder come first, and a list whose codes do not fit is
  dropped.
- [Steam learns the id of a DRM-free game and the address of the computer] → Only for games with files, without an account, at
  most once in seven days. `docs/privacy.md` says so, and stopping the plugin ends it.
- [The public list is not a documented contract] → A changed answer gives a list without a total, not a failure.
- [A damaged or hostile file] → Limits of size and rows, a separate process, and no path from a file is used without a check
  that it is inside the game folder.
- [Another open change edits the same requirements] → `add-emulated-games` also modifies two requirements of
  `desktop-achievements`. The texts here contain its words, so this change must be archived after it.

## Migration Plan

The migration only adds columns with defaults and one table. An older version of the app refuses a newer database, as today. The plugin is
packed by `scripts/gnb stage` like the others. To take the feature back, remove the plugin: the stored rows do no harm.
