# Privacy

The app has no analytics and no telemetry. This is what leaves your computer:

- **GameNode** (`server.gamenode.app`): your sign-in, the text of your searches, and what finds your games in the catalogue:
  - with an account, the store ids of your games. Without one, no store ids, but the titles of the installed store games
    that have no match yet;
  - with or without an account, the title of each DRM-free game. This title can come from the name of the program or folder.
    The app adds the games that it finds in a watched folder by itself, but only those with the title of one game in the list of
    save folders, so other folders and programs there are not sent. With an account, also the store ids that this list knows
    for a DRM-free game;
  - with or without an account, the title of a game without a match when you select it or open its match dialog.

  For the games that it found, the app asks for covers, genres and lengths with their GameNode numbers. When you are signed
  in, also the changes that you make to your library, collections and ratings. With sync on, also your favourites, the play
  time of each game and when you first and last played it. For games whose store has no counter, this is the total that the app
  measured, with a random number for this computer; single sessions stay here.
- **Screenshots**: only when you send them.
- **Pictures**: covers and artworks come from `images.igdb.com` and achievement icons from the servers of the store. When you open
  *Game pictures* of a matched game, the app asks GameNode for the other covers and the artworks with the GameNode number of the game, and
  `images.igdb.com` for their small pictures. What you choose, and a picture from your computer, stay on this computer: GameNode does
  not learn of them, and the cover on your profile does not change.
- **Stores**: the plugin of a store talks to that store, with the sign-in that you gave it. GameNode does not get
  that sign-in.
- **RetroAchievements**: signed in, with that account connected to your GameNode profile, the app asks GameNode for the
  achievements of your emulated games. It compares the game files on your computer and never sends a hash, a file name or a
  list of files. The icons come from `media.retroachievements.org`.
- **Achievements of DRM-free games**: the app reads the files where such a game records its achievements, in the folder of the game and in known
  folders of user data ([the list](local-achievements.md)). It only reads, and what it finds stays on this computer; it is not sent to
  GameNode and not to your profile. Only the copies of the saves take these folders, also to your own Google Drive when you turned that on. Two questions help to find and name them:
  - for a matched game whose folder names no store id, the app asks GameNode for the store ids of that game, with its GameNode number;
  - only when it found such files, it asks the store of the id for the public list of achievements, with only the id of the game and the language,
    without your account. For now this is Steam (`api.steampowered.com`), so Steam sees the id and the address of your computer. The app asks again
    after seven days, after a change of the language, or once a day while an achievement is missing in the list. The icons come from the servers of
    that store.

  Stop the plugin *Local achievements* in *Settings > Plugins* to end all of this. When your saves go to your own Google Drive, these files go with them.
- **GitHub**: the app looks for a new version some minutes after its start and then once a day, with only the name and the
  version of the app; you can switch it off in *Settings > About*. A copy that was built without a public key for updates never
  looks. Also the lists of versions of the game tools (`optiscaler/OptiScaler`, `optiscaler/OptiScaler-nightly` and
  `dashdogy/MFG-Unlocker`), once a day unless you switch it off in *Settings > Tools*, their downloads, and the list of save folders
  ([Ludusavi](https://github.com/mtkennerly/ludusavi-manifest)). On Linux, also the list of Proton releases when you open
  *Settings > Compatibility*, and the version that you install.
- **Your Google Drive**: only when you connect it in *Settings > Backups*. Copies of your saves go there with a record: title and store
  ids of the game, name and system of the computer, times, and the names and folders of the files, which can have the name of your user
  on the computer. The app sees only the files that it made. It talks to `accounts.google.com` (in your browser),
  `oauth2.googleapis.com` and `www.googleapis.com`. GameNode gets nothing of this ([cloud saves](cloud-saves.md)).
- **Windows games on Linux**: the start program [umu](https://github.com/Open-Wine-Components/umu-launcher) downloads the Steam Runtime
  from `repo.steampowered.com` and looks there for a newer one. With the version *Automatic* it also gets a Proton from GitHub.
  Components of winetricks come from the servers of their makers.
- **Plugins of others** can use the network by themselves.

*Settings > About > Report a problem* makes a text that you read first and copy yourself. The app does not send it.

Your data is on your computer, in `%LOCALAPPDATA%\GameNode Desktop` or `~/.local/share/gamenode`.
This includes your play sessions, each change of the play time that a store counts, with its time and the id of the store account,
and the titles of the games that you played. A title stays also after its game leaves the library, so that a summary can name
the game. The history of the counters and these titles are never sent. *Insights* is counted from this data on your computer, without a
request; its results are not kept and not written to the log. *Leave out of statistics* hides the game and keeps its sessions.
Sign-ins, also the one of your Google Drive, are in the Windows Credential Manager or in the keyring of Linux. Without a keyring, they are in a file that only your
user can read. A keyring without a default collection asks for a new password at the first sign-in: that window is of the
keyring, not of GameNode.

On Linux, the browser comes back to the app through the address `app.gamenode`. During a sign-in the app writes
`gamenode-desktop-<id>.desktop` in the `applications` folder of `XDG_DATA_HOME` (or `~/.local/share`) and gives the address back
afterwards. When that does not work, the waiting window says what to do, for example to install `xdg-utils`.
