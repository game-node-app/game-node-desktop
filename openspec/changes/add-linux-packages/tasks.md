# Tasks

## 1. Packages

- [x] 1.1 `packaging/linux/nfpm.yaml` and `packages/devtool`: make both files in `stage --archive`
- [x] 1.2 Tests of the names and the description
- [x] 1.3 Workflows `Release` and `Nightly`: publish, list and cover both files

## 2. The app

- [x] 2.1 `packages/plugin_packages`: leave out `gamenode-desktop`
- [x] 2.2 `packages/i18n`: the text for a copy that cannot update itself
- [x] 2.3 `packages/engine`, `packages/gamenode`: install the new package as root, after a second check
- [x] 2.4 `packages/devtool`: `update.json` names the .deb and the .rpm

## 3. Checks

- [x] 3.1 Install, upgrade, start and remove in containers of Debian 13, Ubuntu 24.04 and 26.04, and Fedora
- [x] 3.2 Update from the app in containers of Debian 13 and Fedora, and changed files in one of Ubuntu 24.04
- [ ] 3.3 A real desktop session: menu, tray, keyring, the question for the password and the sign-in to a store
- [ ] 3.4 The first nightly has both files, and the next one installs over it
