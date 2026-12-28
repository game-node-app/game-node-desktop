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

The package manager owns the files, so the app must not replace them. This was already the rule for a copy that is no AppImage.

## Risks

- A user must install each new version by hand. The README says so, and says that the AppImage updates itself.
- The entry of *Start at login* is in the home folder, and a package must not change home folders. It stays after a removal; the
  README tells the user to switch it off first.
