# Tasks

Set `GNB_VIEWS` as in `AGENTS.md`, and use `-k` while you work. Read `research.md` and `design.md` first. Make one commit for each logical change.

## 1. Proof before code

- [x] 1.1 With UAC on: write a layout and send Ctrl+Shift+F12 from a program with normal rights while RTSS runs with administrator rights. Repeat with a game that has administrator rights, and with a held Shift, Ctrl or Alt. Correct D2 if it fails.
- [x] 1.2 Find how RTSS closes without a forced end, and whether it then writes `Profiles\Config` and the files of the plugins (D4).
- [x] 1.3 Check that detection level 0 for `gamenode.exe` keeps RTSS off our window (D4), and whether the shared memory shows that a load arrived.
- [ ] 1.4 On a computer with a GPU: the sensors of D1, exclusive full screen, and one Vulkan game. This needs a person. Record all of group 1 in `docs/windows-verification.md`.

## 2. Pure parts and storage

- [x] 2.1 Write the text of a layout as a pure function (D1). Tests: each metric, the three models, each position, layout, size and background, hidden, and empty.
- [x] 2.2 Read and change one key of an INI text and keep all other bytes (D4). Tests: missing file, missing section, CRLF, other keys, a value that the user changed later.
- [x] 2.3 Add the migration, `FRESH_SCHEMA`, the cases of `Change` and the reading (D9). Tests in `store_tests.blood`: a round trip of each case, and a new and a migrated database with the same shape.

## 3. Windows shim

- [x] 3.1 Add an elevated start that waits and gives the exit code, with "refused" as an answer of its own.
- [x] 3.2 Add: send a key combination and tell which modifiers are down; register and release a global key; read the state of the RTSS shared memory; turn on the statistics of a process; the profile exports of `RTSSHooks64.dll`. On Linux each one answers "unsupported".

## 4. Elevated actions

- [x] 4.1 Add `--rtss-setup` and `--rtss-remove` with the checks of the arguments (D4). Tests on temporary folders: setup and removal give back the same bytes, key in use, no free slot, a bad argument changes nothing.
- [x] 4.2 Add `--rtss-limit` for the global limit and for one program, with the comparison after the save (D5). Tests: "Same as default" takes the keys out, bad program names, values that are not in `HUD_LIMITS`, a save that did not happen.

## 5. Engine

- [x] 5.1 Add the states of D6 and the look on a worker, without a timer.
- [x] 5.2 Choose the layout (D3) and load it (D2). Tests: start, end, two games, Off during a game, changes in a burst, modifiers held, an administrator window in front, a load without its marker, load at *Play* and a failed launch, RTSS not running, the end of GameNode.
- [x] 5.3 Setup and removal: save the former values first, refuse while a game runs, a refused request, a failed save. Tests for each.
- [x] 5.4 The FPS limit: draft, apply, default and custom, "Same as default", unknown program, shared name, limit left after Off (D5). Tests for each.
- [x] 5.5 Shortcuts (D8) and statistics (D7).

## 6. Screens

- [x] 6.1 Add the texts in both languages. `scripts/gnb texts --check` passes.
- [x] 6.2 Settings > Overlay and the window of a game, with every state of D6, the confirmation of the setup and the FPS limit with *Apply*. Add scenarios to `gn.mock` and `gn.demo`.
- [x] 6.3 The menu item, the row in "On this PC" and Game settings. Tests: on Windows only, one installed game only, and MangoHud on Linux as before.
- [x] 6.4 Big Picture: the same states and actions. Compare 1280×800, 1920×1080 and 3440×1440.

## 7. Guides

- [x] 7.1 Write `docs/rtss.md`: what changes in RTSS, sensors, online games, removal by hand. Update `docs/development.md` and `DESIGN.md`.
- [x] 7.2 Add a note in `.changeset` with `release: minor`, in both languages.

## 8. The whole

- [x] 8.1 Run once: the full tests of the changed packages, `scripts/gnb check gamenode`, `texts --check`, `icons --check` and `openspec validate configure-rtss --strict`.
- [x] 8.2 On Windows with UAC on: setup, a change during a game, two games, Off, default and custom limit, shortcuts, removal. Compare the files of RTSS before and after. Record only what was run.
- [x] 8.3 Measure the memory in the tray against the table in `docs/development.md`.
