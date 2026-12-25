# Tasks

## 1. The limit of a program

- [x] 1.1 In `packages/os/desk_tests.blood`, add a test that runs `sleep` with a limit of one second and expects `DeskError.TimedOut`. It cannot pass today.
- [x] 1.2 Add the limit to `Desk.run` and `DeskError.TimedOut`, and send the limit with the request of `GNOS_OP_RUN`. Change the test services in `packages/engine/engine_tests.blood` and `packages/pluginlab/main.blood`. Test: 1.1 compiles.
- [x] 1.3 Linux shim: read the output, stop the program at its limit, return the new status. Test: 1.1 passes, and "a program runs with its arguments as they are" still passes.
- [x] 1.4 Linux shim: test that a limit of 0 lets a program end by itself, and that an output larger than one pipe buffer arrives whole.
- [x] 1.5 Windows shim: use the limit of the request, set a flag in the timer callback, return the new status; remove `RUN_LIMIT_MS`. Test: the Windows program compiles, and `gn.fieldlab --limits` passed natively; 4.4 proves it with the real helpers.
- [x] 1.6 Give 300 s to the other callers (`work`, `updatework`, `os/setup`). Test: `scripts/gnb check gamenode`.

## 2. Store sign-in

- [x] 2.1 In `packages/engine/engine_tests.blood`, let the test service fail with `TimedOut` for the sign-in helper and expect `.TimedOut` as the result, not `.Closed`.
- [x] 2.2 `packages/engine/login.blood`: pass `Login.timeout` + 60 s and map the failure. Test: 2.1, and a check of the limit that the service received.

## 3. Copies and restores

- [x] 3.1 In `packages/engine/local_tests.blood`, use a backup helper that ends in the middle of a restore. Expect `RestorePartial` and a recovery copy in the history with its reason. It fails today.
- [x] 3.2 Add the case where the helper fails before the write (restore preview). Expect the present error and no recovery entry.
- [x] 3.3 Give each `SaveOp` its limit (D4). Test: a pure function from the operation to its limit.
- [x] 3.4 Report `RestorePartial` and record the recovery copy after the write began (D5). Test: 3.1 and 3.2 pass.
- [x] 3.5 Test that a copy that reaches its limit fails, leaves the old copies readable, and that the next copy works.

## 4. Checks

- [x] 4.1 `scripts/gnb test gn.os` and `scripts/gnb test gn.engine`
- [x] 4.2 `scripts/gnb plugin-test`, because the plugin test program has a `Desk` of its own
- [x] 4.3 `scripts/gnb check gamenode`
- [ ] 4.4 On native Windows: keep a store sign-in open for more than five minutes and then sign in; let another one reach its own time; make a copy and a restore that need more than five minutes. Record the runs in `docs/windows-verification.md`.
