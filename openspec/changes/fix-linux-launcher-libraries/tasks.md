# Tasks

## 1. Heroic in two places

- [x] 1.1 In `packages/plugin_heroic/heroic_tests.blood`, add a test that fails today: the first folder has a game only in
  its library, the second one has it installed. The record is installed and has the folder of the second one.
- [x] 1.2 Add a second test that fails today: both folders have the game installed, and only the install folder of the
  second one exists. The second one is taken.
- [x] 1.3 Add the cases that must keep working: both install folders exist or both are missing (the first one is taken), a
  web page without a folder stays installed, and no id comes twice.
- [x] 1.4 Read each folder into its own `Found`, and choose the record as in D1.

## 2. Launchers from packages

- [x] 2.1 Look up the package that owns the desktop entry of Steam, Heroic and Lutris on Arch, Debian, Ubuntu, Fedora and
  openSUSE. Write the names in the pull request, and correct the list of D3.
- [x] 2.2 In `packages/library/machine_tests.blood`, add a test that fails today: a scan with an id in `exclude_ids` makes no
  entry and is not in the count, and an entry from before is not installed any more.
- [x] 2.3 Take out excluded ids in `scanned`.
- [x] 2.4 Add `exclude_ids` to `packages/plugin_packages/plugin.json`, and a test that the manifest is valid and names the
  checked packages.
- [x] 2.5 Add a test to `packages/engine/play_tests.blood`: a process of a program of an excluded id starts no session.

## 3. Documents and checks

- [x] 3.1 Say in `docs/plugins.md` that `exclude_ids` counts for scans and for the account, and how the two places of Heroic
  are joined.
- [x] 3.2 Run `scripts/gnb test gn.heroic`, `scripts/gnb test gn.packages`, `scripts/gnb test gn.library`,
  `scripts/gnb test gn.engine`, `scripts/gnb plugin-test` and `scripts/gnb check gamenode`.
- [ ] 3.3 On Linux with Steam from the package manager: Steam is not in the library, and an open Steam window starts no
  session. With a Heroic Flatpak and an old folder of the package: an installed game can be played. Record both in
  `docs/linux-verification.md`.
