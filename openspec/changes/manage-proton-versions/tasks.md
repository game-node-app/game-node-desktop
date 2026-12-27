# Tasks

Apply `run-windows-games-with-proton` first.

## 1. Sources

- [x] 1.1 Add the table of sources and the choice of the file of a release to `gn.proton`. Verify: `scripts/gnb test gn.proton` with saved answers of both projects: a present release, an old name of GE-Proton, `aarch64`, `v3`, LLVM, no digest, two fitting files.
- [x] 1.2 Read the releases in a worker, at most once in ten minutes, and tell offline from the limit of GitHub. Verify: engine tests with a local server for each answer.

## 2. Install

- [x] 2.1 Take the download with progress and Cancel, and the hash in parts, out of `updatework.blood` into a function that both use. Verify: `update_tests.blood` passes unchanged.
- [x] 2.2 End a download by the time without new bytes, not by a short total time. Verify: tests with a slow server that goes on and one that stops.
- [x] 2.3 Find the target folder, and the choice between several. Verify: tests for one root, two, none, and a disabled store plugin.
- [x] 2.4 Check, list and unpack the archive with `tar`, and rename the folder into place, as in D3. Verify: tests with small archives in both formats: good, wrong hash, `..`, absolute path, two top folders, no version inside, version that exists, `tar` or `xz` missing.
- [x] 2.5 Add the queue, Cancel in each phase, and the deletion of old leftovers. Verify: tests that nothing named like a version is left after a stop in each phase, and that a leftover of today stays.

## 3. Use and removal

- [x] 3.1 Measure sizes in a worker and count the games of each version from registrations, the default and `execution_tool`. Verify: engine tests with a DRM-free game by choice, one by default, and a store game.
- [x] 3.2 Remove a version as in D4. Verify: tests that refuse a link, a path outside, a folder of the system, a folder that is no version and a version in use, and that a missing default stays set.

## 4. Screens

- [x] 4.1 Add `ProtonView` and its commands to `gn.contract`, and the installed and available lists to the page. Read `DESIGN.md` first. Verify: tests in `screen_tests.blood` for progress, each failure, offline and no Steam.
- [x] 4.2 Add the confirmation of a removal, with the games, and the notices with the hint to restart the store. Verify: screen tests with no game, one, and many.
- [x] 4.3 Add the texts in English and Portuguese, the search rows and the states to `gn.demo`. Verify: `scripts/gnb texts --check`, `scripts/gnb icons --check` and `scripts/gnb build gn.demo --dev`.

## 5. Documents and integration

- [x] 5.1 Update `docs/proton.md` (sources, folders, removal) and Privacy in `README.md`. Verify: both name every address that the change uses.
- [x] 5.2 Add the note in `.changeset`, in English and Portuguese, `release: minor`. Verify: `scripts/gnb change-check` accepts it.
- [x] 5.3 Run the full tests of the changed packages and `scripts/gnb check gamenode`. Verify: all pass, and the memory during a download of 600 MB stays near the idle value.
- [x] 5.4 On real Linux: install a version, cancel one, remove one. Verify: the result, with what was not tried, is in `docs/linux-verification.md`.
- [ ] 5.5 With a real Steam: restart it, use an installed version in a Steam game, and remove a version that a Steam game uses. Verify: added to `docs/linux-verification.md`.
