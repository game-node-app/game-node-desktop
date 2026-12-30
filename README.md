# GameNode Desktop

[![BloodPkg](https://bloodpkg.org/badge/game-node-app/game-node-desktop.svg)](https://bloodpkg.org/pkg/game-node-app/game-node-desktop/)

**All your PC games in one light launcher.** GameNode Desktop puts the games of your stores, your emulators and your
DRM-free folders in one library. It starts them, counts the time that you play and keeps your saves safe, also in your own cloud.

You do not need a GameNode account. There is no telemetry.

[Português](README.pt-BR.md) · **[Download](https://github.com/game-node-app/game-node-desktop/releases/latest)** for Windows and Linux ·
[GameNode](https://gamenode.app) · [Privacy](docs/privacy.md) · [Contributing](CONTRIBUTING.md)

![The library of 1,380 games, with the play time, the status, the rating and the achievements of Path of Exile 2](docs/images/library.webp)

> The app is young, so expect some bugs. Please [report them](https://github.com/game-node-app/game-node-desktop/issues).

## One library

Steam, Epic Games, GOG, Xbox, Heroic, Lutris, emulated and DRM-free games are together. Use filters, groups, favourites,
collections and saved views, or press <kbd>Ctrl</kbd> <kbd>K</kbd> to find a game or an action.

| Search | Grouped by status |
|---|---|
| ![The games of the library with Resident Evil in the title](docs/images/search.webp) | ![The library as a list, grouped by the status on GameNode](docs/images/status.webp) |

- **What do I play now?** Choose a mood and a length, and the app draws a game from your library.
- **Free up space** shows the installed games that you did not play for a while, the largest first.
- **DRM-free games**: add one program, or let the app watch a folder and find new games in it.

## Achievements

See the achievements of Steam, GOG and RetroAchievements in the app, with the date and how rare each one is.

<img src="docs/images/achievements.webp" width="560" alt="The achievements of Risk of Rain 2, with the date and the part of the players that has each one">

## Your play time, with its story

- **Recap**: after a game closes, see the time of the session and the new achievements.
- **Diary**: each game keeps its sessions, your notes and the save copies.
- **Summary**: at the end of a month or a year, see what you played, and copy it as a picture to share.

## Emulators

Add the folder of a console and play with one click. The app knows 49 consoles and systems, and finds RetroArch, DuckStation,
PCSX2, PPSSPP, Dolphin, Ryujinx, Eden and Citron. You can add other emulators, and bring your folders from RetroArch, ES-DE
or EmuDeck.

RetroAchievements needs a GameNode account that is connected to your RetroAchievements account.

## Windows games on Linux

Play DRM-free Windows games with Proton, without Steam. Install and remove versions of GE-Proton and Proton-CachyOS in the
app, and choose a version, a prefix and options for each game. [More about Proton](docs/proton.md).

![The Proton versions on the computer, and those that can be installed](docs/images/proton.webp)

## Your saves, on all your computers

- **A local copy after each session**, with a history that you can go back to.
- **In your own cloud, if you want it**: connect your Google Drive in *Settings > Backups*, and continue on another computer, also
  between Windows and Linux. You do not need a GameNode account, and GameNode does not get your saves.
- **Nothing is replaced without your confirmation.** When both computers have new saves, you choose which ones to use, and the
  others stay in the history.

[How it works](docs/cloud-saves.md)

## And also

- **Works offline**: your library opens without a connection, and your changes are sent when it is back.
- **Light**: on Windows, about 15 MB of memory in the tray and 55 MB with the window open, measured with a library of
  1,385 games. Linux uses more. [How it was measured](docs/development.md#memory).
- **Game tools**: install and remove OptiScaler and MFG Unlocker (experimental) for a Windows game, also on Linux with Proton.
- **Plugins**: each store is a plugin, and you can [write your own](docs/plugins.md) in any language.
- **English and Brazilian Portuguese.**

## With a GameNode account

An account is optional. When you sign in, you can:

- sync your play time and favourites with your profile;
- change the status, the collections and the rating of a game;
- send the screenshots that you choose.

You can switch the sync off at any time. Your achievements, notes and save files are not sent to GameNode.

## What works where

| | Windows | Linux |
|---|:---:|:---:|
| Steam | ✅ | ✅ |
| Epic Games | ✅ | ✅ |
| GOG | ✅ | With Heroic |
| Xbox app, installed games | ✅ | – |
| Heroic and Lutris | – | ✅ |
| Games from the packages of the distribution | – | ✅ |
| Emulators | ✅ | ✅ |
| DRM-free games and watched folders | ✅ | ✅ |
| DRM-free Windows games with Proton | Not needed | ✅ |
| Save backups of store, DRM-free and emulated games | ✅ | ✅ |
| Saves in your Google Drive | ✅ | ✅ |
| Game tools (OptiScaler, MFG Unlocker) | ✅ | Windows games with Proton |

Some parts were not yet checked with real accounts or on each system.
[This list](docs/development.md#not-verified) names them.

## Install

Get the files from the [latest release](https://github.com/game-node-app/game-node-desktop/releases/latest). Both systems need
a 64-bit x86 processor.

**Windows**: start `GameNode-Desktop-Setup-VERSION.exe`. It installs for your user only. The setup program has no code
signature yet, so Windows SmartScreen shows "Windows protected your PC". Compare the SHA-256 of the file with
`SHA256SUMS.txt` on the release page. If it is the same, choose *More info*, then *Run anyway*. The `.msi` file makes the same
installation.

**Linux**: make `GameNode-Desktop-x86_64.AppImage` executable (`chmod +x`) and start it. This file updates itself.

There are also packages for Debian 13, Ubuntu 24.04, Fedora and newer versions. When you update from the app, your system
asks for the password of an administrator.

```sh
sudo apt install ./GameNode-Desktop-VERSION-amd64.deb    # Debian, Ubuntu
sudo dnf install ./GameNode-Desktop-VERSION-x86_64.rpm   # Fedora
```

To remove a package, switch off *Start at login* in the app, and then use `sudo apt remove gamenode-desktop` or
`sudo dnf remove gamenode-desktop`.

<details>
<summary>What the AppImage needs, and how to remove it</summary>

It needs glibc 2.38 or newer (such as Ubuntu 24.04), FUSE, GTK 3, libsoup 3 and, for the sign-in to a store,
WebKitGTK 4.1. Without FUSE, start it with `--appimage-extract-and-run`. The app was run on Ubuntu 26.04 and CachyOS.

To remove the app, delete the file and its sign-in entry: the `gamenode-desktop-*.desktop` in
`~/.local/share/applications` (or in `$XDG_DATA_HOME/applications`) whose `Exec` line names that file.

</details>

The app looks for updates by itself. In *Settings > About* you can switch this off, or choose the nightly channel to get
each change early. When you uninstall the app, your data stays on your computer.

## Privacy

The app has no analytics and no telemetry. It is not fully isolated: to identify your games and find their covers, it sends
their titles or store ids to GameNode. Play time goes only when you are signed in with sync on, and screenshots only when you
send them. Save copies leave your computer only when you connect your own Google Drive, and they go only there. GameNode never
gets the sign-in of your stores or of your Drive.

[docs/privacy.md](docs/privacy.md) lists everything that leaves your computer.

## Contributing

GameNode Desktop is written in [Blood](https://github.com/anomalyco/blood). [CONTRIBUTING.md](CONTRIBUTING.md) tells how
to build it, where the documents are and how to send a change.

## Licence

[GPL-3.0-only](LICENSE)
