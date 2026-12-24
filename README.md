# GameNode Desktop

The desktop app of [GameNode](https://gamenode.app). It puts the games of your stores in one library, starts them,
counts the time that you play, and keeps your GameNode profile up to date.

It is written in [Blood](https://github.com/anomalyco/blood). The version is 0.1.0, and it is still young: the list of
[what nobody verified yet](docs/development.md#not-verified) is public too.

## What it does

- One library for the stores: views, filters, favourites, collections, search and a command palette.
- Finds each game in the GameNode catalogue, with its cover and details.
- Play time and sessions, a recap after each session, a diary for each game, and a summary of each month and year.
- Achievements, and screenshots that you choose to send to your GameNode profile.
- Sync of your library and play time with GameNode.
- English and Brazilian Portuguese.

## Systems

| | Windows x86-64 | Linux x86-64 |
|---|---|---|
| Steam | Yes | Yes |
| Epic Games | Yes | No |
| GOG | Yes | No |
| Xbox app, installed games | Yes | No |
| Games of Heroic and Lutris | No | Yes |
| Packages of the distribution | No | Yes |
| DRM-free games and folder checks | Yes | No |
| Save backups and game tools | Yes | No |
| Copy the picture of a session, a month or a year | Yes | No |
| Stays in the tray when the window closes | Yes | No, closing the window quits |

The Linux edition was built and run only on Ubuntu 26.04.

## Install

There is no published release yet. When there is one, it will be on the
[releases page](https://github.com/game-node-app/game-node-desktop/releases). Until then, build it as below.

**Windows**: start `GameNode-Desktop-Setup-VERSION.exe`. It installs for your user only. The setup program has no
code signature now, so Windows SmartScreen shows "Windows protected your PC". Compare the SHA-256 of the file with the one
on the release page. If it is the same, choose *More info*, then *Run anyway*.

**Linux**: unpack the `.tar.gz` and run `./install.sh`. `./uninstall.sh` removes the app.

Uninstalling keeps your data.

## Build

You need Linux, Blood 0.0.22 and [some system packages](docs/development.md#build-and-run). The Windows program is
built from Linux too.

```sh
scripts/gnb deps        # once; add --windows-sdk to build for Windows
scripts/gnb stage       # dist/linux/GameNode; add --windows for dist/windows/GameNode
scripts/gnb stage --release --archive    # the .tar.gz; with --windows, the setup program
```

## Plugins

Each store is a plugin: a separate program that talks to the app in lines of text, in any language. You can
write one for another store or to add something to the app: see [docs/plugins.md](docs/plugins.md). A plugin is
a normal program of your user. Its permissions limit what it asks of the app, not what it does on your computer,
so install only plugins that you trust.

## Privacy

The app has no analytics and no telemetry. This is what leaves your computer:

- **GameNode** (`server.gamenode.app`): your sign-in, the text of your searches, and the store ids of your games, to find them in
  the catalogue. For a game without a store id, the app sends its title instead. For a DRM-free game, the title can come from the name
  of its program or folder. When you are signed in, also the changes that you make to your library, collections and ratings. With sync on,
  also your favourites, the play time of each game and when you last played it. For games whose store has no counter, this
  is the total that the app measured, with a random number for this computer; single sessions stay here.
- **Screenshots**: only when you send them.
- **Pictures**: covers come from `images.igdb.com` and achievement icons from the servers of the store.
- **Stores**: the plugin of a store talks to that store, with the sign-in that you gave it. GameNode does not get
  that sign-in.
- **GitHub**: a look for a new version of the app once a day, with only the name and the version of the app; you can
  switch it off in *Settings > About*. Also downloads of game tools and of the list of save folders
  ([Ludusavi](https://github.com/mtkennerly/ludusavi-manifest)).
- **Plugins of others** can use the network by themselves.

*Settings > About > Report a problem* makes a text that you read first and copy yourself. The app does not send it.

Your data is on your computer, in `%LOCALAPPDATA%\GameNode\Desktop Blood` or `~/.local/share/gamenode-blood`.
Sign-ins are in the Windows Credential Manager or in the keyring of Linux. Without a keyring, they are in a file that only your
user can read.

## Documents

- [Development](docs/development.md): build, checks and the map of the packages
- [Plugins](docs/plugins.md)
- [Releases and updates](docs/releasing.md)
- [Design](DESIGN.md)
- [Contributing](CONTRIBUTING.md)
- What was run on [Windows](docs/windows-verification.md) and on [Linux](docs/linux-verification.md)

## Licence

[GPL-3.0-only](LICENSE)
