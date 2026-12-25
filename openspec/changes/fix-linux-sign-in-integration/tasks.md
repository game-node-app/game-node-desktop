# Tasks

## 1. The entry and its place

- [x] 1.1 Add `packages/os/setup_tests.blood` with a lab `Desk` that answers for `xdg-mime`. The first test fails today: with a
  given applications folder, the entry is written there and not below `~/.local/share`.
- [x] 1.2 Add tests of `register_handler` and `scheme_handler`: `xdg-mime` is missing, the folder cannot be written, the tool ends
  with an error, another program is still the handler, nobody is the handler, and all is well, also for a program in a
  folder with spaces.
- [x] 1.3 Write both functions as in D1, or use the ones of `add-linux-epic-store-plugin` when they are there. Let
  `claim_scheme` use them, and take the applications folder from `packages/gamenode/main.blood`.
- [x] 1.4 Add a test that fails today: copy A has the address, copy B takes it and gives it back, and A is the handler again with
  an unchanged entry.
- [x] 1.5 Add the cases of D3: the old entry of this program is deleted, the old entry of another copy is kept and gets the
  address back, and the entry of a program that is gone is deleted.
- [x] 1.6 Use one entry for each copy.
- [x] 1.7 Change `packaging/linux/uninstall.sh` as in D3. Check it in a temporary home folder with and without
  `XDG_DATA_HOME`: the entries of the copy go, the ones of another copy and of a launcher stay.

## 2. Tell the user

- [x] 2.1 Add `HandlerTrouble` to `packages/contract`, and an optional value of it to the snapshot.
- [x] 2.2 Add an engine test that fails today: the registration fails, and the snapshot has the reason while the sign-in waits.
  The reason goes away when the attempt ends, and a good registration shows none.
- [x] 2.3 Carry the trouble in `.SchemeClaimed`, keep it in the core, and write its code in the log.
- [x] 2.4 Show the warning in the waiting window of `packages/views/signin.blood`, with a state in `packages/mock` and a test in
  `screen_tests.blood` for each reason.
- [x] 2.5 Add the texts in English and Portuguese, and run `scripts/gnb texts`.

## 3. The keyring

- [x] 3.1 Make the default collection in `secret_set` as in D4. Check that `secret_get`, `secret_delete` and
  `has_secret_storage` never open a prompt.
- [x] 3.2 Add a test to `packages/os/desk_tests.blood` that runs only on a private session bus, like the present test without a
  keyring: with a default collection, a secret is saved, read and deleted.
- [ ] 3.3 On a private bus without a default collection, with `gnome-keyring` and with KDE's Secret Service: save a secret and
  answer the prompt, read it after the service starts again, and close the prompt once. Record it in
  `docs/linux-verification.md`.

## 4. Frames of the sign-in page

- [x] 4.1 Put the decision of D5 in a function of `packages/login` without WebKit types, and add a test for each line of D5 and
  for an address with a user name in it.
- [x] 4.2 Use it in `decide` for the start and for the response.
- [ ] 4.3 On Linux, open a page with a frame of another host in the sign-in window, before and after the change. Check that the
  frame is empty before and loads after, that a link to another host opens in the browser, and that a script cannot move
  the window to another host. Then sign in to Steam. Record it in `docs/linux-verification.md`.

## 5. Documents and checks

- [x] 5.1 Say in `README.md` and `docs/development.md` where the entry is, what the warning means, and that the keyring can ask
  for a password at the first sign-in.
- [x] 5.2 Run `scripts/gnb test gn.os`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`,
  `scripts/gnb test gn.login`, `scripts/gnb texts --check` and `scripts/gnb check gamenode`.
- [ ] 5.3 From the release `.tar.gz` on Arch with KDE and Firefox, also from a folder with spaces: sign in, sign in with a second
  copy, and sign in with `XDG_DATA_HOME` set. Record it in `docs/linux-verification.md`; issue #2 asks for it.
- [ ] 5.4 On Windows, sign in to GameNode once, because `claim_scheme` changes there too. Record it in
  `docs/windows-verification.md`.
