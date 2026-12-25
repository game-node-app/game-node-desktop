# Design

## Context

- `packages/os/shim/windows/desktop.c:239` sets `RUN_LIMIT_MS` to 300 s. Line 265 starts the timer for each program, and `run_too_long` (line 242) ends it with exit code 1.
- `packages/plugin/manifest.blood:107` gives a store sign-in 600 s (`Login.timeout`). The helper has its own timer for this.
- `packages/engine/login.blood:35` reads exit code 1 as `.Closed` and 2 as `.TimedOut`. So the limit of the shim looks like a window that the user closed.
- `packages/engine/savework.blood:149` (`helper`) runs every call to Ludusavi: version, preview, history, copy and restore.
- On Linux, `run_program` in `packages/os/shim/linux/desktop.c` uses `g_spawn_sync` and has no limit. The two systems differ without a reason.

### What happens today when the program is stopped

**Copy.** The output is cut, `ask_helper` fails, and the job is `Failed`. The program was writing in `<copies>.staging`, so the old copies are intact. The next copy removes that folder. Nothing is lost, but a copy that needs more than five minutes never works.

**Restore.** `keep_present` first makes a checked copy of the present saves (`<profile>_recovery_<id>`) and writes `.gamenode-restore-recovery.json`. Then Ludusavi writes with `--force` directly in the save folders. If it is stopped:

1. Some files are replaced and others are not.
2. `ask_helper` fails with `HelperFailed`. The job shows the general error.
3. The code that records the recovery copy (`Meta` with the reason "recovery") is skipped. The copy is in the history, but nothing says what it is.
4. Nothing reads `.gamenode-restore-recovery.json`.

So recovery is possible, but the user is not told.

## Goals / Non-Goals

**Goals:** no working sign-in, copy or restore is stopped by a general limit; an interrupted restore tells the truth and shows the way back.

**Non-Goals:** automatic repair, a new design of the job queue, a way to stop a copy.

## Decisions

### D1. The caller gives the limit

`Desk.run` gets a limit in seconds; 0 means none. Each caller chooses: the short tools keep 300 s.

*Alternative considered:* a larger limit for all, such as one hour. A card image or a version question that hangs would then block its worker for an hour, and a large restore could still be cut.

### D2. A reached limit is a separate failure

The shim returns its own status and `Desk.run` fails with `DeskError.TimedOut`. Partial output is dropped. The timer callback sets a flag before it stops the program, so the exit code does not decide.

*Alternative considered:* a special exit code. A program can return any code, so this repeats the present mistake.

### D3. Linux follows the same limit

The Linux shim starts the program in a process group of its own, reads its output and stops the group when the time is over. When the program ends, the shim reads what is in the pipe and does not wait for a child that keeps the pipe open. The parameter then means the same on both systems, and the tests, which run only on Linux, can prove it.

*Alternative considered:* ignore the limit on Linux. This is less code, but the parameter would be wrong there and no automatic test could cover the new failure.

### D4. The limits

| Call | Limit |
| --- | --- |
| Store sign-in | `Login.timeout` + 60 s; the timer of the helper normally ends first |
| Ludusavi version, preview, history, restore preview | 300 s |
| Ludusavi copy, also the recovery copy | 2 h |
| Ludusavi restore that writes | none |
| Card images, `xdg-mime`, `tar`, `install.sh` | 300 s |

A copy can be stopped safely because it writes in a second folder. A restore cannot. If it hangs, the user can close the app as today.

*Alternative considered:* no limit for the copy too. A program that hangs would then block all later copies until the app is closed.

### D5. After the write began, a failure is a partial restore

`execute(.Restore)` knows when `keep_present` ended. From there each failure becomes `RestorePartial`, and the job returns the `Meta` of the recovery copy. A failure before that point keeps its present error, because no save changed.

*Alternative considered:* restore the recovery copy automatically. If the first restore failed because the disk is full or a file is locked, the second write would fail too, and with less control.

## Risks / Trade-offs

- **A restore that hangs blocks the save worker.** Accepted: a stop in the middle damages saves.
- **A child process can keep the output pipe open after the program is stopped.** This is so today. The native run checks the sign-in window, which has child processes.
- **The changed signature touches all test services.** The compiler finds each place.
- **`fix-linux-sign-in-integration` also calls `xdg-mime` through `Desk.run`.** The change that comes second must use the new limit in these calls.

## Open questions

- If the app or the computer stops during a restore, there is no message at the next start. The marker file has what is necessary to show one. Should this be a later change? Recommendation: yes, a separate change, because it needs a new state in the interface.
