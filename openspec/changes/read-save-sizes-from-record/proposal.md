# Proposal

## Why

The history of save copies starts the backup program 2 + 2N times for N copies: a version check before each question, and a complete restore plan of each copy only to learn its size. Each plan also reads the present saves. This happens after each finished backup and when the saves dialog or the diary opens, and it holds the worker that makes backups and restores.

## What Changes

- The sizes of the copies come from the record that Ludusavi keeps beside them. Its restore plan adds up the same numbers.
- A copy whose size the record cannot prove is asked from the restore plan, as today.
- One history request checks the version of the helper once, and again when the helper file changed.

## Out of scope

- How a copy is made or restored. Both keep their own version check, and a restore keeps its complete plan.

## Impact

- `packages/engine` (`savework`, `copysizes`). No new text, no database change.
