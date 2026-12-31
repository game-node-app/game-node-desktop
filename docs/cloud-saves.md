# Saves in the cloud

GameNode can keep the copies of your saves in your own Google Drive, and bring them to your other computers. This page says how
it decides, which files it makes, which addresses it uses, and how to make the Google client that a build needs.
A build without a client shows nothing about this.

## For the user

1. *Settings > Backups > Cloud*, then *Connect* in the row *Google Drive*. The sign-in is in your browser. A GameNode account is not needed.
2. The newest copy of each game goes to Drive. Then the app looks for the saves of installed games without a copy. Saves above 100 MB are only
   listed, and you choose which ones to send.
3. After that, each new copy goes by itself. On another computer with the same Google account, newer saves wait on the page *Cloud saves*.
   **The app never replaces saves without your confirmation**, and it copies the present saves first.

Each game has a mode in its save window:

| Mode | Sends copies | Tells about newer saves |
|---|---|---|
| Sync (usual) | Yes | Yes |
| Backup only (usual when the store of the game syncs its saves) | Yes | No |
| Off | No | No |

*Disconnect* deletes the sign-in from this computer. All copies stay, here and in Drive. To end the access at Google too, remove GameNode in
[the connections of your Google account](https://myaccount.google.com/connections). That also ends the sign-in with Google on the GameNode website, and
the access of your other computers, until you allow it again.

## How the app decides

Clocks do not decide. Each version names the versions that it follows, and each computer remembers the version that it had last. A version is
newer only when it follows that one. When the saves changed on both sides, the app asks which ones to use, and keeps the others in the history.
Two copies with the same content are the same, also when their folders have other names.

The app reads the saves after each session, at its start and when you look for new versions. It sends nothing before it saw once what is in Drive.
When automatic copies are off for a game, nothing goes by itself, but the app still says that Drive has newer saves or a conflict.

A game is recognised by its store and store id, else by its title in the list of save folders, when only one local game has it. An emulated game is
recognised by its system and the content of its file. For other games, *More > Link to another game in the cloud* makes the link.

## Files in Drive

```text
GameNode Saves/
  <title>/
    <time> <computer>.zip     the copy, as Ludusavi made it
    <time> <computer>.json    the record: what the copy is, and which versions it follows
```

- The record goes last. A version without a record does not exist for any computer.
- Files never change. You may rename or move them: the app finds them by hidden properties, not by name. You may also delete a version: delete both
  files.
- Drive keeps as many versions of a game as *Copies kept per game* says, and also each newest version and each version of an open conflict.
- The record has the title and store ids of the game, the name of the computer and its system, times, the folders of the user and of the game, and the
  names and check sums of the files. So the name of your user on the computer is in it.
- The app asks for the scope `drive.file`. It sees only files that it made, not the rest of your Drive.

### Achievement files

A copy of a DRM-free game also has the folders where the game records its achievements ([places](local-achievements.md)), with everything in them. Some
games keep their saves there too, and not in the usual folder. A record of a version with a file from such a folder has
`"form": 2`; all others have `"form": 1`. The fields are the same. An app from before this does not know where these files belong, and would refuse the
whole version. With form 2 it leaves the version alone, says that an update is necessary, and keeps the saves of both sides. This app reads both forms.

On a computer that never had such a folder, the restore first waits for one read of the game, which tells where its files belong. An older version
without the file leaves the present one as it is.

## Between Windows and Linux

The files go to the folders of this computer: its user, its Documents folder (also when Windows keeps it in OneDrive), its game folder, its prefix. Every target is shown before a restore, and one target without a
safe place stops the whole restore. The registry files of a prefix never come from Drive. Registry values of Windows do
not go to a prefix, and the window says so. The prefix must exist, so start the game once first. When your saves changed after the window showed the restore, the app does not replace them without a copy of them. Saves of a native Linux version do not go to the
Windows version, or the other way. Saves of emulators do: they go to the folder that the emulator uses on this computer. When it uses several folders,
only one of them counts: the first one that is there.

When a folder or file of a prefix already exists with another letter case, the restore uses the name that is there, also in nested
folders. When a folder has two entries whose names differ only by letter case, the restore stops and names the path, and writes nothing.
A new folder or file keeps the name of the record. Native Linux saves keep their letter case.

## Addresses

| Address | For |
|---|---|
| `accounts.google.com` | The sign-in, in your browser |
| `oauth2.googleapis.com` | The key for one hour |
| `www.googleapis.com` | The files, the address of the account and its space |
| `127.0.0.1`, a free port | The answer of your browser, for at most five minutes |

One look for new versions is one request. The app looks after its start, when its window gets the focus, before a game starts, and every 15 minutes.
The refresh token is in the same protected storage as the GameNode sign-in. It is not in the database, copies of the data, logs or the
problem report.

## The Google client of a build

For the maintainer. Do this once:

1. In the [Google Cloud console](https://console.cloud.google.com/), make a project and switch on the **Google Drive API**.
2. *Google Auth Platform*: choose *External*, and give the name of the app, a support address, the home page and the privacy page. Add only the scope
   `https://www.googleapis.com/auth/drive.file`. Google lists it as non-sensitive.
3. *Clients*: make a client of the type **Desktop app**. No redirect address is needed.
4. *Audience*: **publish the app**. In the state *Testing*, only listed users can connect, and their sign-in ends after seven days.
5. Put the client id in `CLIENT_ID` in `packages/drive/client.blood`.
6. Save the secret as the repository secret `GAMENODE_GOOGLE_SECRET` in GitHub Actions. The builds give it to `scripts/gnb stage` as
   `GNB_GOOGLE_SECRET`, which writes `assets/google-secret.txt` in the package. A package without this file shows nothing about Google Drive.

Google does not treat the secret of a desktop client as confidential: each copy of the app has it, and PKCE protects the sign-in. It is not in the source,
so that it can change without a commit and programs that search for secrets do not find it. To change it, make a new secret in the
Google console, save it in GitHub, and delete the old one only when most users have the new release: older copies stop with the old secret.

The app never revokes its access: Google ends the grants of all clients of a project together, and the GameNode website uses the same project.

For the same reason, no other client of the project should ask Google with `include_granted_scopes=true`. With it, the key that the website gets at a
sign-in would also open the Drive files of a user who connected this app. The login library of the website (Better Auth) sends it unless its Google
provider has `includeGrantedScopes: false`.

**Never change the client id after a release.** Files belong to the client that made them, and another client does not see them. The release check
refuses such a change. It compares with the last stable release and with the nightly build.

To try a client without a build, start the app with `GAMENODE_GOOGLE_CLIENT=<id>` or `<id>:<secret>`. A value that cannot be read gives an
app without Google Drive.

## Code

Google Drive is the only provider now. The screens already say "the cloud" and show the provider as a row, but the engine knows only one.

`gn.cloud` has the rules without I/O: records, portable paths, versions, matching and retention. `gn.drive` has the sign-in and the calls, with a
made-up Google for tests (`gn.drive.Fake`). In the engine, `cloud.blood` has the states and `cloudwork.blood` the jobs.
