# Design

## One tool for both packages

`stage --archive` runs nfpm with one description, `packaging/linux/nfpm.yaml`. `dpkg-deb` and `rpmbuild` would need two descriptions and
two more programs on each computer. nfpm is one file: `stage` downloads it from a fixed address and checks its SHA-256, as it
does for the runtime of the AppImage.

## The place of the files

The app looks for its files beside its real path, so the staged folder goes whole into `/opt/gamenode`, and `/usr/bin/gamenode` is a link.
The code of the app needs no change, and `/opt` is the place for programs that do not come from the distribution.

## Dependencies

The list has the libraries that `readelf -d` names. The .rpm names libraries and not packages, because distributions give
other names to the packages. The .deb names packages with both forms, `libgtk-3-0t64 | libgtk-3-0`. The list is written by
hand, so a new library of the app must be added there.

## Updates

The package manager owns the files, so the app gives the new package to `apt-get` or `dnf`. That needs root, and `pkexec` shows the
question of the desktop for the password.

`pkexec apt-get install FILE` would be shorter, but another program of the user could change FILE between the check and the installation.
So `pkexec` starts `gamenode --install-package`, whose program and keys belong to root. It copies the package first and checks the copy:
the signature, a newer version, the size and the hash. The policy of polkit names only this program with this word, and asks for the
password each time (`auth_admin`).

The main program does this work and not a second one, because it already has the keys and the code for the signature. This start comes before any
file or setting of the user is read.

## Risks

- A system without `pkexec`, for example one without a desktop, only gets the download page. Both packages recommend it.
- The nightly key can also sign what the process of root installs, when the caller names the nightly channel. An administrator must still
  give the password.
- The entry of *Start at login* is in the home folder, and a package must not change home folders. It stays after a removal; the
  README tells the user to switch it off first.
