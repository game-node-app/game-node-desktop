# Proposal

## Why

On Windows, every program that the app runs and waits for is stopped after five minutes. Two of them can need more:

- **Store sign-in.** The window may stay open for ten minutes. A person who needs six minutes, for example to wait for a code by e-mail, sees the window disappear, and the app reads this as "the user closed the window".
- **Save copies and restores.** A copy that needs more than five minutes can never succeed: each try starts from zero. A restore is worse. It writes directly over the present saves, so a stop in the middle leaves some old and some new files. The user then reads "The backup program did not work correctly" and does not learn that the saves changed, or that a copy of the former saves exists.

## What Changes

- The caller of a program says how long it may run. There is no hidden limit for all programs.
- A program that is stopped because of its limit gives its own result, not exit code 1.
- The sign-in helper gets the time of the store's manifest and a margin. If the limit is reached, the result is "timed out", not "closed".
- A copy may run for two hours. A restore that writes has no limit. The short questions to the backup program keep five minutes.
- When a restore fails after the write began, the app says that part of the saves may have changed, and the copy of the former saves is shown as a recovery copy.

## Out of scope

- An automatic repair after a failed restore. The user restores the recovery copy from the history.
- A restore that is cut because the app or the computer stopped. See the open question in the design.
- The limit of 16 MiB for the output of a program.
- A progress bar or a Stop button for copies.

## Impact

- `packages/os` (`desk.blood`, both desktop shims), `packages/engine` (`login`, `savework`, `saves`, `work`, `updatework`), and the test services in `packages/engine` and `packages/pluginlab`.
- No new text: `RestorePartial` exists in English and Portuguese. No database change.
