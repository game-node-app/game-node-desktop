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
| Steam (including Linux native/Proton visibility & control) | Yes | Yes |
| Epic Games (including native Linux AppImage launcher) | Yes | Yes |
| GOG | Yes | No |
| Xbox app, installed games | Yes | No |
| Games of Heroic and Lutris | No | Yes |
| Packages of the distribution | No | Yes |
| DRM-free games and watched folder checks | Yes | Yes |
| DRM-free Windows games with Proton, and a manager of Proton versions | Not needed | Yes ([proton.md](docs/proton.md)) |
| Save backups (Ludusavi, store, DRM-free & emulators) | Yes | Yes |
| Game tools (OptiScaler) | Yes | No |
| Copy the picture of a session, a month or a year | Yes | Yes (Wayland `wl-copy` / X11 `xclip`) |
| Stays in the tray when the window closes & autostart | Yes | Yes (StatusNotifierItem tray & XDG autostart) |

The Linux edition was built and run on Ubuntu 26.04 and CachyOS.

## Install

There is no published release yet. When there is one, it will be on the
[releases page](https://github.com/game-node-app/game-node-desktop/releases). Until then, build it as below.

**Windows**: start `GameNode-Desktop-Setup-VERSION.exe`. It installs for your user only. The setup program has no
code signature now, so Windows SmartScreen shows "Windows protected your PC". Compare the SHA-256 of the file with the one
on the release page. If it is the same, choose *More info*, then *Run anyway*.

`GameNode-Desktop-VERSION.msi` makes the same installation, for people who need a package for Windows Installer.

**Linux**: make `GameNode-Desktop-x86_64.AppImage` executable (`chmod +x`) and start it. It needs glibc 2.38 or newer (such as
Ubuntu 24.04), FUSE, GTK 3, libsoup 3 and, for the sign-in to a store, WebKitGTK 4.1. Without FUSE, start it with
`--appimage-extract-and-run`. To remove the app, delete the file and its
sign-in entry: the `gamenode-desktop-*.desktop` in `~/.local/share/applications` (or in `$XDG_DATA_HOME/applications`) whose
`Exec` line names that file.

Uninstalling keeps your data.

## Build

You need Linux, Blood 0.0.24 and [some system packages](docs/development.md#build-and-run). The Windows program is
built from Linux too.

```sh
scripts/gnb deps        # once; add --windows-sdk to build for Windows
scripts/gnb stage       # dist/linux/GameNode; add --windows for dist/windows/GameNode
scripts/gnb stage --release --archive    # the .AppImage; with --windows, the .exe and the .msi
```

## Plugins

Each store is a plugin: a separate program that talks to the app in lines of text, in any language. You can
write one for another store or to add something to the app: see [docs/plugins.md](docs/plugins.md). A plugin is
a normal program of your user. Its permissions limit what it asks of the app, not what it does on your computer,
so install only plugins that you trust.

## Privacy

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
  time of each game and when you last played it. For games whose store has no counter, this is the total that the app
  measured, with a random number for this computer; single sessions stay here.
- **Screenshots**: only when you send them.
- **Pictures**: covers come from `images.igdb.com` and achievement icons from the servers of the store.
- **Stores**: the plugin of a store talks to that store, with the sign-in that you gave it. GameNode does not get
  that sign-in.
- **GitHub**: a copy that was built with a public key for updates looks for a new version once a day, with only the name and the
  version of the app; you can switch it off in *Settings > About*. A copy without a key never looks, and *About* says so;
  the source code has no key yet. Also downloads of game tools and of the list of save folders
  ([Ludusavi](https://github.com/mtkennerly/ludusavi-manifest)). On Linux, also the list of Proton releases when you open
  *Settings > Proton*, and the version that you install.
- **Windows games on Linux**: the start program [umu](https://github.com/Open-Wine-Components/umu-launcher) downloads the Steam Runtime
  from `repo.steampowered.com` and looks there for a newer one. With the version *Automatic* it also gets a Proton from GitHub.
  Components of winetricks come from the servers of their makers.
- **Plugins of others** can use the network by themselves.

*Settings > About > Report a problem* makes a text that you read first and copy yourself. The app does not send it.

Your data is on your computer, in `%LOCALAPPDATA%\GameNode Desktop` or `~/.local/share/gamenode`.
Sign-ins are in the Windows Credential Manager or in the keyring of Linux. Without a keyring, they are in a file that only your
user can read. A keyring without a default collection asks for a new password at the first sign-in: that window is of the
keyring, not of GameNode.

On Linux, the browser comes back to the app through the address `app.gamenode`. During a sign-in the app writes
`gamenode-desktop-<id>.desktop` in the `applications` folder of `XDG_DATA_HOME` (or `~/.local/share`) and gives the address back
afterwards. When that does not work, the waiting window says what to do, for example to install `xdg-utils`.

## Documents

- [Development](docs/development.md): build, checks and the map of the packages
- [Plugins](docs/plugins.md)
- [Windows games on Linux](docs/proton.md)
- [Releases and updates](docs/releasing.md)
- [Design](DESIGN.md)
- [Contributing](CONTRIBUTING.md)
- What was run on [Windows](docs/windows-verification.md) and on [Linux](docs/linux-verification.md)

## Licence

[GPL-3.0-only](LICENSE)
