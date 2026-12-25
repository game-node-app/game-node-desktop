# Proposal

## Why

A user who tried a Steam game with Proton and went back to Steam's default sees the game as *Proton* until its next start,
although Steam already installed the Linux build. The badge, the Execution filter and the details are wrong, and wrong at the
moment when the user checks whether the change worked. This is stage D of the experiment in GitHub issue #14.

## What Changes

- The record in Steam's `compat.vdf` decides only while the installed depots do not say the opposite. When the user has chosen
  no tool for the game, and all installed depots with a known system belong to the other build, the depots decide.
- The five stages of the experiment become a test.

## Out of scope

The rest of issue #14: telling the default from a choice, a conversion that is not finished, the version of the selected
tool, and changing the tool from GameNode.

## Impact

- `packages/plugin_steam`: `compat.blood`, `steam_tests.blood`.
- `docs/steam-linux-execution.md`: the order of the sources.
- No change of the record fields, the engine, the contract or the screens.
