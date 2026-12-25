# Tasks

## 1. Tests that fail today

- [x] 1.1 In `engine_tests.blood`: sign in, take a library job out of `c.jobs`, sign out and sign in again, then run the
      old job with a server that refuses. The user is still signed in and the credential is still in the lab.
- [x] 1.2 The same with an old `.Infer` or `.Suggest` job of `localwork.blood`, and with a job of a guest that is
      refused after the sign-in.

## 2. The number of the session

- [x] 2.1 Add `Auth.session` and `AuthEvent.Rejected(u64)`. In `tests_tests.blood`: the present number signs out and
      asks for the deletion once; an old number and 0 change nothing; the number grows with each verified session.
- [x] 2.2 Add `Api.session_no` and fill it in `api_of`. Assert that no request has it in its address, headers or body.
- [x] 2.3 Give `rejected` the `Api`, and use it in `work.blood`, `localwork.blood` and `pluginwork.blood`. Tests 1.1 and
      1.2 pass.
- [x] 2.4 Pass `c.auth.session()` in `play.blood` and `measured.blood`. Add a test for each: a late `Unauthorized`
      with an old `gen` changes nothing, and a present one signs out.
- [x] 2.5 Change the line of `journal`, with a test for a late refusal.

## 3. Checks

- [x] 3.1 `scripts/gnb test gn.account`, `scripts/gnb test gn.engine`, `scripts/gnb check gamenode`.
- [ ] 3.2 Run the program with a test server that answers one library request late with 401. Sign out and in during the
      wait, start the program again, and see the user still signed in. Record it in `docs/linux-verification.md`
      or `docs/windows-verification.md`.
