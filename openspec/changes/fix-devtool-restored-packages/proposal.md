# Proposal

## Why

Every pull request fails in CI, also one that changes only documents. The jobs stop with "official dependency … cannot be verified …; run blood pkg fetch".

The CI cache keeps `~/.cache/gamenode-blood`, with the views and their `package.lock`. The packages themselves are in `~/.cache/blood`, which is not in the cache. When `package.lock` is still right, the tasks skip `blood pkg lock`, and that was the only step that downloaded the packages. The first run without a cache is green, and each later run that finds the cache is red.

The same happens to a contributor who deletes `~/.cache/blood`.

## What Changes

- When a task keeps an existing `package.lock`, it runs `blood pkg fetch`, which downloads only what is missing.
- `scripts/gnb` does the same before it builds its own program.

## Out of scope

- A change of what the CI cache keeps, or of its size.
- The locks of the views (`fix-devtool-install-and-view-lock`).

## Impact

- `packages/devtool` (`views`) and `scripts/gnb`. The app does not change.
- The capability `desktop-repository-tasks`, which `fix-devtool-install-and-view-lock` also adds to, with other requirements.
