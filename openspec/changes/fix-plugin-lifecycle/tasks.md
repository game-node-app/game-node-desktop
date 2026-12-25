# Tasks

## 1. A failed update

- [ ] 1.1 In `packages/engine/plugin_tests.blood`, add a test that fails today: an installed plugin with a known release
  asks for the update, the lab server answers with an error, and afterwards the plugin is not busy, the page has the
  problem `download`, and a second `.Update` starts another download.
- [ ] 1.2 Add the cases of a file with another sum and of a file that is no package.
- [ ] 1.3 Add a test in which the update of one plugin is refused while another plugin is being installed: the other one
  stays busy.
- [ ] 1.4 Add `update` to `PluginEvent.Refused`, fill it in `offer_file` and `.Download`, and change the core as in D1.

## 2. A stopped extension

- [ ] 2.1 Add a test that fails today: a resident extension ends three times within ten minutes, then a game starts and
  the settings are saved. No `.Event` job may be there.
- [ ] 2.2 Add the same check for an extension that is not resident and answered `changed_files`.
- [ ] 2.3 Return from `tell_extension` for a plugin in `px.problems`. Check in the test that the next event arrives after the
  user stops and starts the plugin.

## 3. Versions

- [ ] 3.1 Add cases to "versions compare by number" in `packages/plugin/plugin_tests.blood`; the first one fails today:
  `beta.9` before `beta.10`, `alpha` before `alpha.1`, `alpha.1` before `alpha.beta`, `rc.1` before the release, equal
  versions with another build part, and a number of thirty digits.
- [ ] 3.2 Compare the pre-release parts as in D3.
- [ ] 3.3 Add a case to `packages/plugin_pack/pack_tests.blood`: from a list with `beta.9` and `beta.10`, the newest is
  `beta.10`.

## 4. Documents and checks

- [ ] 4.1 Say in `docs/plugins.md` how versions are ordered, and that a stopped extension gets no events.
- [ ] 4.2 Run `scripts/gnb test gn.plugin`, `scripts/gnb test gn.plugin_pack`, `scripts/gnb test gn.engine`,
  `scripts/gnb plugin-test` and `scripts/gnb check gamenode`.
