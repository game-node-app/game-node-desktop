# Tasks

Set `GNB_VIEWS` as in `AGENTS.md`, and use `-k` while you work. Look at `screens/` before group 5. Make one commit for each
logical change.

## 1. Store

- [x] 1.1 Add the migration with both tables, the move of `custom_cover` and the empty column (design D2, D3), and the same shape in
      `FRESH_SCHEMA`. Test in `store_tests.blood`: a database of version 21 with an own cover opens with that cover in `chosen_entry_pictures`,
      and a new and a migrated database have the same shape.
- [x] 1.2 Add `ChosenPicture` and `NoChosenPicture` to `Change`, and read the choices at the start. Test a round trip for both owners and both
      kinds, a replaced choice, a removed one, and that `Adopt` and a sign-out leave them.

## 2. Which picture shows

- [x] 2.1 Take the choices into `Machine` and resolve the cover by D1 in `row_of` and `row_of_indexed`. Tests: entry before game before default; two
      stores with one game; an own cover that stays after a match; another match. Run `scripts/gnb test gn.library`.
- [x] 2.2 Replace `has_artwork` with `artwork_file` in `DetailView` and `HomeGame`, and use it in `wanted`, `detail`, `home` and
      `recap_image`. Do not fetch the default artwork of a game with a chosen one. Tests: chosen, default and no artwork, and an entry without a
      match that has an own artwork. `scripts/gnb check gamenode` passes.
- [x] 2.3 Remove `Registration.custom_cover` and let `artwork.set` store a choice for the entry. The tests of `artwork.get` and `artwork.set` pass
      without a change of the protocol (`scripts/gnb plugin-test`).

## 3. GameNode and files

- [x] 3.1 Add `Api.cover_options` and `Api.artworks`, without `personalizeCovers`. Tests with recorded answers: labels, all four kinds, an
      unknown kind (shown as alternative), a bad image id (left out), the filter and the order of D9, the limit of 60, 404 and 401.
- [x] 3.2 Add the jobs that fetch a small picture, fetch or copy a chosen one, and keep an own file for a cover or an artwork (D4). Tests: names, a file
      over 20 MB, a text file with the ending `.png`, a cancelled dialog.
- [x] 3.3 Leave `own-` and `local-` out of the wall of the sign-in page. Test it.

## 4. Engine of the window

- [x] 4.1 Add `PicturesView`, `PicturesInput` and their handling in a new file of `gn.engine` (D5, D6). Tests with the lab server: open, choose, default,
      own file; late answers after a close; two choices in a row with the answers in the wrong order; a failed fetch that keeps the former choice; no request
      without a match.
- [x] 4.2 Test that no request with `cover/<id>/mine` or `personalizeCovers` leaves the app, with sync on, when a cover is chosen and reset.
- [x] 4.3 Clean `options/` and unused files at the close and at the start (D7, D8). Tests: a file that two games use stays; nothing is deleted when the choices
      could not be read.
- [x] 4.4 Handle missing files at the start (D10). Tests: an IGDB file is fetched again; an own one shows the default and keeps its row; without a connection nothing is
      lost.
- [x] 4.5 Update `docs/offline.md` and `docs/privacy.md`: opening the window asks GameNode for the options and `images.igdb.com` for the pictures; choices and own files
      stay here. Check both against the requests in the tests of 4.1 and 4.2.

## 5. The window

- [x] 5.1 Add the texts of the design to `texts.json`; `scripts/gnb texts --check` passes. Remove the texts that nothing uses any more.
- [x] 5.2 Draw the window in a new file of `gn.views`, with fictional pictures in `gn.mock` and `gn.demo --go pictures:<key>`, `pictures:<key>:artwork` and scenarios for
      loading, failed, no match and none. Compare `gn.demo --shot` with 02 to 08 and 10 in `screens/`, in both languages.
- [x] 5.3 Ask the loader only for the tiles near the view, and for nothing after the close. Test `wanted` for 60 options.
- [x] 5.4 Add the keyboard and the names of the tiles. Tests in `screen_tests.blood`: arrows, Home, End, Enter, one stop for Tab, Escape, focus back to the control that
      opened the window, "Artwork 2, selected".
- [x] 5.5 Add the ways in: the button of the detail pane, both menus, Game settings (01 and 09 in `screens/`). Test that a menu of several games does not offer it.
- [x] 5.6 Remove the picked cover that waits for Save: `PickCover`, `ResetCover`, `DiscardCover`, `picked_cover`, `cover_error` and what only they used. The tests of Game
      settings pass, with one for "cancel after a choice".
- [x] 5.7 Add the window to section 6 of `DESIGN.md`, and a note in `.changeset` with `release: minor`, in both languages. `scripts/gnb change-check main` passes.

## 6. The whole

- [x] 6.1 Run once: the full tests of the changed packages, `scripts/gnb check gamenode`, `scripts/gnb plugin-test`, `texts --check`, `icons --check` and
      `openspec validate choose-game-pictures --strict`.
- [x] 6.2 Run the program on Linux with a real library: an IGDB cover, an own cover, an artwork, two stores with one game, a restart without a connection, an update from the
      former version with an own cover. Record it in `docs/linux-verification.md`.
- [x] 6.3 Measure the memory with the window closed, open with 20 artworks, and closed again, against the table in `docs/development.md`. Closed must be within the 2 MB by which runs
      differ. Result on Linux: 3 to 6 MB stay in the heaps of glibc and do not grow with more openings; with one heap the difference is 0. The
      maintainer accepted this on 2026-12-29. The table is of Windows, so the limit of 2 MB is checked there with 6.4.
- [ ] 6.4 Do 6.2 on Windows and record it in `docs/windows-verification.md`. Leave this open if no Windows computer is at hand.
