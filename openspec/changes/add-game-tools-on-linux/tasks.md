# Tasks

## 1. Rules and engine

- [x] 1.1 Measure with a real Proton which names Wine takes from the game folder, with and without the override
- [x] 1.2 Merge the library with the variables of the user in `gn.proton`, with tests
- [x] 1.3 Set the override at the start of a DRM-free game, with a test of the environment
- [x] 1.4 Offer the tools on Linux and refuse native games, with tests
- [x] 1.5 Find a game that runs in Wine, with a test that uses a real process
- [x] 1.6 Take the case of the names from the folder, with a test that installs and removes

## 2. Store plugins and screens

- [x] 2.1 Add `launch_options` to the manifest and fill it for Steam, with tests
- [x] 2.2 Show and copy the launch options; offer the tools in the menus, the details and the settings, with tests
- [x] 2.3 Texts in English and Portuguese

## 3. Guides and checks

- [x] 3.1 `docs/proton.md`, `docs/plugins.md`, `docs/development.md`, `README.md`, `README.pt-BR.md` and the note of the change
- [x] 3.2 Tests of `gn.engine`, `gn.views`, `gn.proton` and `gn.plugin`, `scripts/gnb check gamenode`, `scripts/gnb plugin-test`, `texts --check`
- [ ] 3.3 On native Linux with a real game: install OptiScaler, see its menu in the game, and remove it. Record it in `docs/linux-verification.md`
