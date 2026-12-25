# Design

## Context

- `packages/devtool/views.blood`, `ensure_locked`: returns at once when `package.lock` is there and its stamp is right. It does not look at the packages.
- `scripts/gnb`: has the same rule for `tools/build/package.lock`. It matters when the source of the tasks changes and the program is built again.
- `.github/actions/setup/action.yml`: caches `~/.cache/gamenode-blood` only.

Measured on Linux with Blood 0.0.22:

| Case | Result |
|---|---|
| `check gn.plugin_pack`, kept view, empty package cache | The error of CI |
| The same with the package cache | ok |
| `blood check` in `tools/build`, empty package cache | The error of CI |
| `blood pkg fetch` in the view of `gn.engine`, empty package cache | 4 packages in 7.6 s |
| `blood pkg fetch --offline` again | 4 packages verified in 0.04 s |

## Goals / Non-Goals

**Goals:** a kept `package.lock` is enough to start a task on a computer without the packages.

**Non-Goals:** a faster CI; a task without network on a computer that never had the packages.

## Decisions

### D1. Fetch each time a lock is kept

`ensure_locked` runs `blood pkg fetch` in the view instead of returning at once. With the packages in place it needs a few hundredths of a second and no network. Blood itself decides what is missing and verifies the hashes, so this repository needs no knowledge of the layout of Blood's cache.

*Alternatives considered:*
- Look for the folders in `~/.cache/blood/pkgs`. It saves these hundredths, but it depends on private files of Blood.
- Cache `~/.cache/blood/pkgs` in CI. Old caches stay wrong, and a contributor with a clean cache still gets the error.
- Run `blood pkg lock` each time. It asks the network each time.

### D2. The same step in `scripts/gnb`

The script fetches when it keeps its own lock. It does so only when it must build the program, not at each start.

## Risks / Trade-offs

- **A batch runs the fetch once for each package.** With about 35 packages this adds one or two seconds to `check-all`. If the measurement in the tasks shows more, one fetch per distinct `package.lock` is enough.
- **Without network and without the packages the task still fails.** The message is then the one of `blood pkg fetch`, which names the address it could not reach.
