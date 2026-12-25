# Proposal

## Why

These are defects of the repository tasks. They cost contributors time and can test the wrong files.

- `scripts/gnb install --dir /mnt/d/...` installs the app in a wrong place, or fails, because the Windows setup program gets the path of WSL. The message of the task shows the right Windows path, so the cause is hard to see.
- When the setup fails, the task says that the reason is "in its own window". The task starts it with `--quiet`, and then there is no window.
- `gnb check`, `test` and `build` for one package lock its view. `check-all`, `test-all`, `stage` and `plugin-test` do not. When two people, terminals or agents work at the same time, one task can change a view while the other compiles it. The result is an error without a cause, or a build with mixed files.
- `gnb gc` can remove a view, and also its lock file, while another task uses it.

## What Changes

- `gnb install` gives the setup the Windows path, and refuses a folder that is not on a Windows drive before it builds anything.
- The error of a failed setup says how to see the reason.
- Every task that prepares a view holds its lock from the first change until its last use.
- `gnb gc` leaves out the views that are in use, says so, and does not delete lock files.

## Out of scope

- Different exit codes of the setup program.
- The clean form of `--dir` inside the setup program (`fix-windows-setup-folders`).
- A limit for how long a task waits for a lock.
- Running two tasks at the same time in one view.

## Impact

- `packages/devtool` (`install`, `views`, `stage`, `plugintest`, `gc`, and their tests).
- One sentence in `docs/development.md` about tasks at the same time. The app itself does not change.
- A new capability, `desktop-repository-tasks`: no present specification describes these tasks.
