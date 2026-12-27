## Summary

<!-- What changes for the user or the project? -->

## Why

<!-- The problem, motivation or issue. Use "Closes #..." when it applies. -->

## Scope

- [ ] Engine / core
- [ ] Views / UI
- [ ] Store plugin or plugin SDK
- [ ] OS / platform (Linux / Windows)
- [ ] Database or migration
- [ ] Documentation / OpenSpec

Platforms affected:
- [ ] Windows
- [ ] Linux
- [ ] Both

## Specification and release note

- [ ] OpenSpec updated (change id: `...`), or this is not a behaviour/specification change
- [ ] `.changeset` note added in English and Portuguese (`release: patch|minor|none`; no `major`, the app stays 0.x for now)
- [ ] No release note is needed (documentation only, CI, refactoring)

## Checks

- [ ] `scripts/gnb check gamenode`
- [ ] `scripts/gnb test <package>` for changed packages
- [ ] `scripts/gnb plugin-test` (when a plugin, plugin host or SDK changed)
- [ ] `scripts/gnb texts --check`
- [ ] `scripts/gnb icons --check`
- [ ] `scripts/gnb change-check origin/main`
- [ ] `openspec validate <change> --strict` (when OpenSpec changed)

Native verification (do not claim a check that was not run):
- [ ] Linux: recorded in `docs/linux-verification.md` if relevant
- [ ] Windows: recorded in `docs/windows-verification.md` if relevant
- [ ] Not required for this change

## Screenshots

<!-- For UI changes, before/after images or a short description. -->

## Breaking changes or migration

<!-- Remove this section when there is none. -->
