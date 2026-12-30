# Tasks

Set `GNB_VIEWS` as in `AGENTS.md`, and use `-k` while you work. Read `design.md` and look at `screens/` before group 5. Make one commit for each logical change.

## 1. Proof with a real game

- [ ] 1.1 Before any code: write by hand a file in `<data>/mangohud/` and the text of D6 into a Proton game and a native game in Steam. Check that the overlay shows, that a changed `fps_limit` reaches the running game, and that the file
      of D2 hides everything, also after the toggle key. Record it in `docs/linux-verification.md`. If the container cannot read the file, correct D1 first. This needs a person with a Steam account.

## 2. Store and files

- [x] 2.1 Add migration 23, `FRESH_SCHEMA`, the cases of `Change` and the reading at the start (D8). Tests in `store_tests.blood`: a round trip of each case, a switch that was on becomes Default with `user_file`, no switch leaves
      `user_file` at 0, and a new and a migrated database have the same shape.
- [x] 2.2 Write the text of a profile as a pure function (D1, D2). Tests: each metric on and off, the three models, each layout, Off, the lines of the user last, and the check of a line with its number.
- [x] 2.3 Add the jobs for the files (D1, D3, D9). Tests: replace a link without a change of its target, a missing user file, one job for many Default games, cleaning at the start, nothing after a failed read.

## 3. Starts by GameNode

- [x] 3.1 Add the variables and the wrapper of D4 to the starts of DRM-free games, native and with Proton, and remove `ProtonOptions.mangohud`. Tests with a fake `mangohud` in `PATH`: each start of D4, not installed, a variable of the user
      that wins, GameMode together with it.
- [x] 3.2 Do the same for emulated games. A Flatpak emulator starts as before. Test both.

## 4. Stores

- [x] 4.1 Add `launch.get` and `launch.set` to `gn.plugin`, `gn.plugin_sdk`, the host and `docs/plugins.md`, with `launch_changes`, the limits and the codes (D5). Tests: default `unsupported`, a foreign plugin with the field is refused, limits.
- [x] 4.2 Steam (D6). Tests with files made for them: no key, no section, empty text, arguments only, variables before, text of the game tools before, our part twice, `gamescope`, `mangohud` with a path, quotes and backslashes in the user's text, a changed file during the work, Steam open, a removal
      that gives back the same bytes, and a large file.
- [x] 4.3 Heroic (D7). Tests: missing file, global list, own list, unknown fields stay, switch on without the mark, removal, Flatpak, program open.
- [x] 4.4 Lutris (D7). Tests: no `system`, `system` with other keys, own `env`, comments stay, each refused form, global switch, removal gives back the same bytes, Flatpak, program open.
- [x] 4.5 Run `scripts/gnb plugin-test`.

## 5. Engine and screens

- [x] 5.1 Add `contract/hud.blood`, `engine/hud.blood` and `engine/hudwork.blood` (D9). Tests: parent and child metrics, first Custom is a copy, Custom returns, activation after the file, late answers after a close or for another game, `in_store` after a pasted text, each code to its
      `HudReach`, a plugin that starts the game, no store name in the engine.
- [x] 5.2 Add the texts of the design to `texts.json`. `scripts/gnb texts --check` passes. Remove the texts that nothing uses any more.
- [x] 5.3 Draw the profile form and the preview in `views/hud.blood`, and the page in `views/settings_hud.blood`, with its topic and its search entry. Compare with 01 and 02.
- [x] 5.4 Draw the window with every row of the table of states. Add scenarios to `gn.mock` and `gn.demo --go hud:<key>`. Compare `gn.demo --shot` with 03 to 07 in both languages, and at a window width that puts the preview above.
- [x] 5.5 Add the entry points (08, 09). Tests: not on Windows, not for several games, not for a game that is not installed; Escape returns to Game settings with its unsaved fields.
- [x] 5.6 Keyboard and names in `screen_tests.blood`: the position grid is one stop with arrows, names of the cells, focus returns to the control that opened the window, the preview is one image.

## 6. Guides and specifications

- [x] 6.1 Correct `docs/proton.md` (GameNode now changes the launch options of Steam after a click; how to remove the text by hand; online games), `docs/emulators.md` and section 6 of `DESIGN.md`.
- [x] 6.2 Correct "Options of a Windows game" in `openspec/changes/run-windows-games-with-proton`, which names the MangoHud switch: MangoHud is now configured in its own window.
- [x] 6.3 Add a note in `.changeset` with `release: minor`, in both languages. `scripts/gnb change-check main` passes.

## 8. Big Picture (Tela grande)

- [x] 8.1 Add the Big Picture route `GameHud(key)` and the Settings topic `Hud`, opened from Game Options, Game Settings and the Proton row, closing the engine window on pop, exit or tab change. Tests in `views/bp_tests.blood`.
- [x] 8.2 Draw the controller screen in `views/bp_hud.blood`: 16:9 stage with the shared preview, mode deck or source row, grouped metric toggles, pickers, state actions, status card, facts strip and ultrawide details card. Add picker titles, option sources, controller and click handling.
- [x] 8.3 Add demo steps and scenarios (`--go bp:settings:hud`, `--go bp:game-hud:<key>`), compare 1280×800, 1920×1080 and 3440×1440 screenshots, and keep the texts in `packages/i18n/texts.json`.
- [x] 8.4 Update `DESIGN.md`, this design, the proposal and the `desktop-big-picture` delta spec.

## 7. The whole

- [x] 7.1 Run once: the full tests of the changed packages, `scripts/gnb check gamenode`, `scripts/gnb plugin-test`, `texts --check`, `icons --check` and `openspec validate configure-mangohud --strict`.
- [x] 7.2 Cross-build for Windows and check that no MangoHud control shows there. Record only what was run.
- [ ] 7.3 On Linux with real programs: a DRM-free Windows game, a native one, an emulator, Steam with Proton and native, Heroic and Lutris. For each: activate, change during the game, Off, remove. Compare the file of the store before and after. Record it in
      `docs/linux-verification.md`, and leave open what was not possible.
- [x] 7.4 Measure the memory with the window closed, open and closed again, against the table in `docs/development.md`.
