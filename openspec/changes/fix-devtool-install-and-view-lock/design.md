# Design

## Context

- `packages/devtool/install.blood:105`: `where` uses `to_windows(w.dir)`, but line 108 calls `setup_args(w.dir)` with the original path. `to_windows` returns a path that does not start with `/mnt/<letter>/` without a change, so `/home/...` also goes to the setup.
- `packages/devtool/install.blood:110`: "it says why in its own window". `setup_args` always has `--quiet`, and `packages/setup/main.blood` shows its error only without it.
- `packages/devtool/views.blood:223`, `blood`: opens `.<name>.lock` and locks it for the whole command.
- `packages/devtool/views.blood:196`, `prepare_view`: writes the files of the view and its lock file for packages, and takes no lock. `blood_all` (check-all, test-all), `build_all` in `stage.blood` and `plugintest.blood` use it.
- `packages/devtool/views.blood:309`, `gc_views`: removes the folder of a package that is gone, and its `.lock` file, without a lock.
- `packages/devtool/gc.blood`: the removal of unused objects takes the lock without waiting and leaves out what is busy. The removal of the views of a deleted worktree does not; it only uses the rule of one hour.

The views are normally per worktree, but two terminals in one worktree, or `GNB_VIEWS`, share them.

## Goals / Non-Goals

**Goals:** a view does not change while a task reads it; `gnb install --dir` does what it says.

**Non-Goals:** more speed, or a queue of tasks.

## Decisions

### D1. One conversion, used for the message and the setup

`install` converts the folder once, checks that the result starts with `X:\`, and uses this one value everywhere. The check comes before the build, which needs minutes.

*Alternative considered:* convert inside `setup_args`. The message and the argument would again be two computations.

### D2. The text of the error

"the setup program ended with <code>. Start <Setup.exe> in Windows without `--quiet` to see the reason. The app may be open, or the disk full." The program stays in its temporary folder after a failure, so the path in the text works.

*Alternative considered:* a different exit code for each reason. This is useful, but it changes the setup program for a developer task only.

### D3. `prepare_view` takes the lock and gives it back to the caller

A new `lock_view(name)` is used by `blood` and `prepare_view`. `prepare_view` returns the open lock with the view. A batch keeps all of its locks until its last program ended, and the operating system frees them if the task is stopped.

*Alternative considered:* lock only while the files are written. The compiler reads the files after that, so the main problem would stay.

### D4. Always in the order of the names

A batch sorts and deduplicates its packages by name and takes the locks in this order. Two batches then cannot wait for each other. No task takes a second set of locks while it holds one: `archive` calls `build_all` twice, and the first set is free before the second.

*Alternative considered:* one lock for all views. `gnb check gn.views` would then wait for a complete `test-all`.

### D5. A task that waits says so

The first try does not wait. If the view is busy, the task prints "waiting for the view of <name>" once and then waits.

### D6. `gc` leaves out what is busy, and keeps lock files

`gc` takes each lock without waiting. If this fails, the view stays, and the summary counts it. The `.lock` file is never deleted: if one task deletes it while another waits for it, a third can make a new one and two tasks have "the" lock. An empty file for each former package is a small price. For the views of a deleted worktree the whole folder goes, but only after all of its locks were taken without waiting.

*Alternative considered:* the rule of one hour for all. A long build is not protected by it.

## Risks / Trade-offs

- **`test-all` holds many locks for minutes,** and a `check` of one package waits. The message of D5 explains it.
- **The number of open files grows with the packages.** It is far below the usual limit of 1024.
