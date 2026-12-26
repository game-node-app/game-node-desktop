# Tasks

## 1. Writing files

- [x]  In `packages/engine/plugin_tests.blood`, add a test that fails today: with `x.txt.new` in the folder,
  `files.write` of `x.txt` leaves `x.txt.new` with its content, and `x.txt` has the new text.
- [x]  Add the cases that must keep working: a link at `x.txt.new` and its target stay as they are, a link at `x.txt` is
  refused, a new private value has mode `0600`, and a file that is replaced keeps its mode (Linux).
- [x]  Write once with `std.sys.Fs.write` in `write_whole`.

## 2. Kinds of data

- [x]  Add a test of `shared_data` that fails today: `com.example` gets `permission_denied` for
  `data.get`, `data.publish` and `data.remove` of `com.example.shelf.games`, and `data.list` does not show it.
- [x]  Add the cases that must keep working: `com.example.shelf` uses the kind, and `com.example` uses it when
  `scope.kinds` names it.
- [x]  Add one function for own kinds as in D2, and use it for the four methods.

## 3. Reserved id

- [x]  Add a test to `packages/plugin/plugin_tests.blood` that fails today: a manifest of the user with the id
  `org.gamenode` is refused with `reserved`. `org.gamenodes.x` is accepted.
- [x]  Add the same check for the id of a bundle to `packages/plugin_pack/pack_tests.blood`.
- [x]  Compare both ids with one function in `gn.plugin`.

## 4. Finding games

- [x]  Add a test that fails today: a provider of the user with an optional `library.discovery` is installed without it,
  and no `.Scan` job is made for its store.
- [x]  In the same test, give the permission and expect a scan, take it away while the scan runs and expect that its answer
  changes nothing, and check that the saved games are still in the database.
- [x]  Change `refresh_plugins` as in D4. Check that the official stores are scanned as before.

## 5. Documents and checks

- [x]  Say in `docs/plugins.md` which kinds a plugin has without asking, that `org.gamenode` is reserved, and that a store
  without `library.discovery` is not asked for its games.
- [x]  Add the change of the kinds to the release notes of the next version.
- [x]  Run `scripts/gnb test gn.plugin`, `scripts/gnb test gn.plugin_pack`, `scripts/gnb test gn.engine`,
  `scripts/gnb plugin-test` and `scripts/gnb check gamenode`.
- [ ] 5.4 On Windows, run the test of 1.1 natively, because the rename works in another way there. Record it in
  `docs/windows-verification.md`.
