# Tasks

## 1. The tray after a late start

- [ ] 1.1 In `packages/engine/tray_tests.blood`, test `tray off` and then `tray on`: `background_supported` is true again and the menu texts are sent again. This documents the part that works.
- [ ] 1.2 Windows shim: at `TaskbarCreated` add or change the icon and send the result (D1). Use one function for the first try and for this one. Test: the Windows program compiles; 4.4 proves it.
- [ ] 1.3 In `packages/views/app_tests.blood`, test that a visible window stays visible when `background_supported` becomes true.

## 2. What is given back

- [ ] 2.1 In a test file of `packages/os`, add a table test for `scheme_return` with all cases of D3, also with other capital letters in the path.
- [ ] 2.2 Write `scheme_return` and use it in `release_scheme`, which now gets the path of the program. Test: 2.1.
- [ ] 2.3 Test on Linux that an empty former program starts no `xdg-mime default`.

## 3. The engine

- [ ] 3.1 In `packages/engine/engine_tests.blood`, test a sign-in without a former program: after it ends there is one `ReleaseScheme`. It fails today.
- [ ] 3.2 Test that a second claim that answers "" does not lose the first name. It fails today.
- [ ] 3.3 Test that a start without a sign-in gives back once, and that nothing is given back while a sign-in is pending.
- [ ] 3.4 Add the flag and the changed job (D4, D5). Tests: 3.1 to 3.3.

## 4. Checks

- [ ] 4.1 `scripts/gnb test gn.os`
- [ ] 4.2 `scripts/gnb test gn.engine` and `scripts/gnb test gn.views`
- [ ] 4.3 `scripts/gnb check gamenode`, also for Windows
- [ ] 4.4 On native Windows: end the Explorer process, start the app, start Explorer again. The icon comes, closing the window keeps the app, and Settings shows the start options.
- [ ] 4.5 On native Windows, look at the registry before, during and after a sign-in: without a former program, with one in `HKCU`, with one only in `HKLM`, and after the app was ended by force during a sign-in. Record 4.4 and 4.5 in `docs/windows-verification.md`.
- [ ] 4.6 On native Linux: sign in, and check that the default program of the address is as before. Record it in `docs/linux-verification.md`.
