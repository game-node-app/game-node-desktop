# Design

## Context

See `proposal.md` for the reasons. The engine runs Ludusavi for one game at a time with a private configuration (`savework.blood`), and keeps the history itself. The limits of the repository apply: the core does no I/O, workers end, memory is a feature, and our code is Blood.

### What was tried

On 2026-12-27, on Linux, with the released programs of Ludusavi 0.31.0 and 0.32.1. The Windows program ran in Wine, not on Windows. No real game and no real Google account was used.

| Trial | Result |
| --- | --- |
| Engine tests with 0.32.1 pinned and `GN_TEST_LUDUSAVI` set | 258 of 259 pass. The other one also fails with 0.31.0: its file names have `:` and a tab, which our path rules refuse |
| The same without these two rules for full Linux paths (D11) | All 259 pass with their first names. Copy and restore also work for the names `C:` and names with a new line or the byte 1. A name with `\` still fails: the program gives no JSON, and the copy is reported as failed |
| Windows copy to a prefix, `scan.redirectWine` on, prefix in `customGames[].winePrefix` | Documents, AppData, LocalLow and ProgramData arrive in the prefix. The game folder needs our own redirect |
| Copy of a prefix to Windows, other user | The same, in the other direction |
| Copy of one prefix to another | Files arrive. **`system.reg` and `user.reg` were written to the old prefix**, so they must be left out |
| `restore.toggledPaths` with the stored paths of both files | They are skipped, on both systems |
| Windows user `ana` to `bob` | Needs our redirect of the user folder. Registry values arrive |
| Windows path without translation on Linux | The program reports an error for each file and writes nothing |
| Zip copies in all directions, and folders and zips in one history | Work |
| `mapping.yaml` cut down to one copy, with only its zip | Valid, and can be restored |
| `validate` | Finds a missing file and a damaged zip. Does **not** find changed content of the same size in the folder form. It looks **only at the newest copy**: with an older damaged copy it says valid |
| `restore --preview` without the zip, or with a damaged one | Works: it reads only `mapping.yaml` |
| Real `restore` of a damaged zip | Writes nothing, exit is a failure |
| Program killed at six moments of a copy | The record was readable and valid each time |
| Disk full | The earlier copies stay, the new one is dropped, exit is a failure |
| Broken `mapping.yaml` | The program refuses and deletes nothing |
| Store game with its saves in a prefix, called as today | No file found. With `--wine-prefix <pfx>` it is found |
| `/run/media/...` in `safe_file_rule`, and a record with `semantics` in `copy_sizes` | Both refused by our present code |
| Resumable upload (start, 308, last part), DELETE and a local server for the browser answer | Work with `gn.net` and `std.sys.Net` as they are |

## Goals / Non-Goals

**Goals:** no silent replacement or loss; the same behaviour with a wrong clock, a crash or two computers at once; one engine for local and cloud restores.

**Non-Goals:** a general file sync, live sync during play, and support for a second cloud now. The service `gn.drive.Cloud` is the place where another one fits.

## Decisions

### D1. Our own Drive client, not the cloud function of Ludusavi

The function of Ludusavi needs rclone. It asks for the scope `drive` (the complete Drive), uses `rclone sync`, which deletes what the source does not have, and knows no versions with a parent. The shared Google client of rclone is being retired. rclone adds an 85 MB program.

`packages/drive` has the sign-in and six calls: token, about, list, upload in parts, download and delete. `gn.net` already sends, reports progress and writes a download to a file. An upload reads parts of 8 MiB, so its memory does not grow with the save.

*Alternative:* call rclone directly. It gives more clouds, but costs the size, a second store for the sign-in and a program to keep up to date.

### D2. Sign-in

OAuth for desktop apps: the system browser, PKCE (S256), a random `state`, and a server on `127.0.0.1` with a free port that takes one answer and closes, also after five minutes. The scope is `drive.file`, which Google lists as non-sensitive. The refresh token goes to `Desk.secret_set` with the name `cloud-google`; the access token stays in memory.

The client id is a constant in `gn.drive`. The secret is not in the source, because the repository is public: GitHub Actions gives it to `scripts/gnb stage`, which writes it to `assets/google-secret.txt` in the package, and a package without this file has no client. `GAMENODE_GOOGLE_CLIENT` replaces both for a test. Google says that the secret of a desktop client is not confidential: each copy of the app has it, and PKCE protects the sign-in. An exchange on the GameNode server would hide it, but then the tokens of the users would pass through that server. **The client id must never change after the first release:** files belong to it, and another client does not see them. `scripts/gnb` refuses a release that changes a value that was not empty.

A disconnect only deletes the sign-in from this computer. It does not call the revoke address of Google: the website of GameNode has its clients in the same Google project, and a revoke ends the grants of all clients of a project. The user can end the access in their Google account. The same sharing has a second effect: a client that asks with `include_granted_scopes=true` gets a token with the scopes that the user granted to any client of the project. So the website should ask without it (`includeGrantedScopes: false` in Better Auth), or its server would receive tokens with `drive.file`. That change is in the repository of the server. It is a precaution: no code of the server uses the scope, so it does not block a release.

### D3. Files in the cloud

The visible folder `GameNode Saves` has one folder for each game. Each version has two files that never change:

1. `<time> <computer>.zip`: the copy as Ludusavi made it.
2. `<time> <computer>.json`: the record. It is sent last, so a version without a record does not exist for any computer.

The record has: form number, version id, parents, up to 200 ancestors, game identities, title, computer name and id, system, time, play seconds, size and SHA-256 of the zip, the user folder, game folder and prefix of the source, the content list of D5, and the part of `mapping.yaml` for this copy. `appProperties` of the record has kind, game, version and parents, so one list call shows what is new. The app finds files by `appProperties`, not by name, so the user may rename or move them. Zips without a record that are older than two days and from this computer are deleted.

*Alternative:* the hidden `drive.appdata` folder. It is safer against accidents, but the user could not see or take their saves.

### D4. Versions decide, not clocks

Each version names its parents. A head is a version that no other version names as a parent or an ancestor. Each computer keeps, for each game, the version that it last sent or restored (`base`).

| Saves on disk against `base` | Heads | State |
| --- | --- | --- |
| Same | `base` | In sync |
| Changed | `base` | Copy and send with `base` as the parent |
| Same | One, with `base` in its ancestors | Pending |
| Changed | One, with `base` in its ancestors | Conflict |
| No saves here, with or without `base` | One | Pending |
| No `base`, saves here | One, other content | Conflict |
| Any | One, equal content (D5) | In sync; `base` becomes this head |
| Any | More than one, or ancestors unknown | Conflict |

There is no "newest" file that two computers could overwrite, so two uploads at once give two heads and no loss. The answer to a conflict is a version with all heads as parents. Deletion for the retention takes the oldest first and never a head.

The answer names only the heads that the user saw. A version that arrives before the answer is sent stays beside it, so the conflict stays. A copy that was made while an older one of the same game was on its way follows that one when it arrives.

### D5. Equal content and portable paths

The content list has for each file a portable path, its size and the SHA-1 that Ludusavi records. A portable path starts with one mark: `<user>`, `<documents>` (Windows can put this folder elsewhere, for example in OneDrive; in a prefix it is often a link), `<public>`, `<programData>`, `<drive:c>`, `<game>`, `<chosen>`, `<saves:N>` (kind N of the saves of an emulator, such as the memory cards; each computer has one folder for it, the one that its emulator uses) or `<linuxHome>`. Paths with Windows marks are compared without case. Links are resolved first, because Ludusavi reports the real paths. Registry files of a prefix are not in the list and do not count as saves: each new prefix has them, and they would make a conflict on each new computer. Registry values of Windows are one hash.

Whether the disk changed comes from `backup --preview` against the last local copy, joined with the list of that copy.

### D6. Restore on another computer

One function, `restore_plan`, makes the private configuration for local and cloud restores:

1. Put the copy and the cut `mapping.yaml` in a new folder in the private data, also for a local copy: `validate` checks only the newest copy of a history, and so the checked bytes are the restored ones. Check the SHA-256 of a download, then run `validate`.
2. Redirects from the record to this computer: game folder, user folder, documents, chosen folder, emulator folders, and the drive of the prefix. For cloud versions `redirectWine` is off, so that only our redirects place files.
3. For cloud versions, always skip `system.reg`, `user.reg` and `userdef.reg` of the source: a record can say anything about its computer. For local copies, skip them when the prefix differs.
4. Preview. The targets must be exactly the files of the record. Each target must differ from an untranslated foreign path, lie below a place that the profile of this game has or could have, and pass `safe_file_rule`. One bad target stops all.
5. The present steps follow: check that the game is stopped, a copy of the present saves, a look whether they are still those of the plan (else `SavesChanged`), restore. Then `base` is this version.

The preview needs only `mapping.yaml`, so the confirmation shows the targets before the zip is downloaded. After the download, steps 1 to 4 run again, and other targets stop the restore.

The prefix must exist, because Ludusavi checks it. Step 4 checks the result for each file and does not trust the redirects. A store names the prefix of a game only after its first start, so a store game on Linux without a prefix and without saves gets the answer "start the game once", and not "another system".

Restores run one after the other. Each one goes through: record, plan, answer of the user, present saves to the cloud (only for a conflict), download, restore. A failure ends only its own game.

A path that goes to a prefix uses the exact letter case of each folder and file that already exists there, also in nested folders. When a folder has two entries whose names differ only by letter case, the restore stops with `BadName`, writes nothing and leaves the saves untouched. A name with no existing entry keeps the letter case of the record. Native Linux paths are case-sensitive and keep the letter case of the record. The resolved path is used for the safety checks, the plan targets, the Ludusavi redirects and the inspection after the restore; Ludusavi gets a redirect for each file whose path changed.

### D7. Identity of a game

The record has the keys `store:<number of the store in GameNode>:<id>`, `list:<title in the save list>`, `rom:<system>:<hash>` and `emulator:<definition>`, as far as they are known. Matching goes in this order: link of the user, store key, then title when exactly one local game has it. A new cloud history gets a random game id; the keys only find it. Matches with GameNode are not used, because save identity does not depend on them.

A game without known saves whose store key or plain title fits a cloud history is searched once, so that a newly installed game gets its history before its first play. The title in the save list still decides whether it is the same game.

A link by title between different stores is only a proposal in effect: the first restore needs a confirmation, and different present saves give a conflict.

### D8. What Ludusavi 0.32.1 now does for us

| Our code today | Decision |
| --- | --- |
| Copies the whole history to `.staging` before each copy, with a journal and a swap | **Remove.** The program keeps the earlier copies after a failure and a kill. The check after the copy that the game is stopped stays: when it fails, the version gets the reason `WhileOpen`, is not sent, and a new copy follows. `mend` stays to finish a swap of an older app |
| Refuses a restore when the prefix changed (`other_prefix_of`) | **Remove.** The translation of Wine paths, with D6 |
| Checks nothing in a copy before a restore | **Use** `validate` on the selected copy alone (D6), and the check that `restore` does itself |
| Reads failures from every field of the answer (`has_failure`) | **Keep**, and also read the new `failed` and `errors` fields |
| Pauses of 1.1 s in tests, because copies are named by the second | **Remove.** Copies in one second now get different names |
| Extra folders for a broken record | **Use** the refusal of the program and show it |
| Sizes from `mapping.yaml` (`copysizes.blood`) | **Keep.** `backups --api` still has no sizes. The reader must learn the block `semantics`, or each copy in a prefix costs a restore plan again |
| `folder/**` made to `folder` | **Keep.** 0.32.1 still leaves out the files directly in the folder |
| Safe places, replaced marks, no search in store folders | **Keep.** The program has no such limits |
| Copy of the present saves before a restore | **Keep.** The program does not make one |
| End of a session, waiting time, queue | **Keep.** `watch` is a second process that asks for programs all the time and does not know our sessions, prefixes or stop checks |
| `--full-limit` for each call | **Keep.** The new setting for each game gives the same |

All calls get `--no-interactive`. New copies use `--format zip --compression zstd`. The private `config.yaml` is written for each call, because 0.32.1 completes the file in a form that 0.31.0 cannot read.

### D9. Saves of store games on Linux

A plugin gives `wine_prefix` in the `fields` of a record. Steam: `steamapps/compatdata/<id>/pfx` of the library that has the prefix. Heroic: `winePrefix` of the game settings, else of `config.json`, else the prefix that Heroic shares, with `/pfx` for Proton. Lutris: `game.prefix` of the game file. The engine takes a full path with `drive_c` in it.

The stop check for such a prefix reads `WINEPREFIX` and `STEAM_COMPAT_DATA_PATH` of the running programs through `ProcessRule.variables` and compares real paths. The present mark `PREFIX_MARK` covers only programs that GameNode started.

`safe_file_rule` accepts `/run/media/<user>/<disk>/...`; the other places below `/run` stay closed.

### D10. Engine, data and screens

- The rules without I/O (portable paths, records, the table of D4, matching, retention) are the package `gn.cloud`, so that they can be tested without the engine. In the engine, `cloud.blood` has the states, and `cloudwork.blood` has the jobs. Events start a pass over all games; without one, a pass runs once a minute, or every two seconds while something waits, because a library can have hundreds of games. Uploads use a lane of their own, so a slow network does not hold local copies; one transfer runs at a time. An upload continues after a stop of the network; after a restart of the app it begins again, because its address allows writing without a sign-in and is not saved. Waits after a failure: 30 s, 2 min, 10 min, then each hour or when the connection returns.
- Migration 19: `cloud_account` (one row, no token; `provider` names the cloud, now always `google`, so that another one needs no new form of the table), `cloud_games` (owner, game id, mode, base, linked by the user), `cloud_versions` with their parents and the hashes of their keys, `cloud_uploads` with their parents. `backup_versions.reason` gets `WhileOpen`. Content lists are read again from the record files, which are kept in the cache folder; they are not a column.
- The connection belongs to this computer and not to the GameNode account, as the local copies do. A sign-out of GameNode does not change it.
- Screens: a card in Settings > Backups; the page Cloud saves, in the app menu when a cloud is connected; a message on Home; the window before a start; the state in the game page and the save dialog.

### D11. File names with `:` and control characters

Commit 4fe100f0 refuses both everywhere, and one such file stops the copy of the whole game.

| Rule | Use on Linux | Use on Windows |
| --- | --- | --- |
| `:` after the drive | None. It is a normal character | Real. `ntuser.dat::$DATA` is the same file as `ntuser.dat` but passes the comparison with the sensitive names, and `a.sav:x` writes a hidden stream |
| Control characters | None. Paths reach the program as JSON text in its configuration, so a new line cannot add a rule | Windows does not allow such names |

So both rules stay only for paths that do not start with `/`. The checks of folders, `..`, sensitive names, the data folder and the prefix do not depend on them and stay. No rule in the present save list has a second `:`.

Two things follow. `literal_path` uses the bytes 1 and 2 as its own marks, so a file with such a byte could be missing from the recovery copy; it must replace the characters in one pass. The list of targets shows control characters as `\n` or `\u0001`, so that a name cannot look like two lines.

## Risks / Trade-offs

- [The Wine translation is experimental] → The program is pinned, D6 checks each target, a recovery copy is made, and the tests with the real program run each direction.
- [Some games keep other files on each system, or a save is bound to an account of the store] → The app cannot know this. The recovery copy and the history bring the old state back. The mode of a game can be Backup only.
- [A user plays from the store with old saves] → A conflict, and both versions stay.
- [Full copies use space in Drive] → The retention applies, equal content is not sent, zstd makes copies smaller, and the card shows the space.
- [Google limits a client id for all users together] → One list call for a look, waits after 403 and 429, and at most four looks in an hour in the tray. Only a look without an answer is tried sooner: after 1, 2 and 10 minutes, then every 15.
- [Old folder copies with changed content of the same size] → `validate` does not see it; this is as today. New copies are zips with check sums.
- [The direct write to the history was tried on Linux only] → Task 1.6 does the kill and disk-full trials on Windows before the staging code goes away in a release.

## Migration Plan

1. Ludusavi 0.32.1 with the present behaviour, then the removals of D8. Old copies stay as they are.
2. Prefix and SD card. These two steps are useful without the cloud and can be released first.
3. The cloud, not visible in a package without the secret.
4. The secret in the release build.

Rollback: an older app reads neither migration 19 nor zips made by 0.32.1 for sure. As for each migration, the app makes a copy of its data first. Files in the cloud are not touched.
