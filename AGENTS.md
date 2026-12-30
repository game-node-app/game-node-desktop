# Contributor instructions

- NEVER block the UI thread. Run blocking I/O, image decoding and resizing,
  expensive computation, and waits on background workers or asynchronous tasks.
  Keep UI callbacks and rendering updates short; send completed results back to the
  UI thread.
- Follow the commit-message convention in [CONTRIBUTING.md](CONTRIBUTING.md).
  It applies to AI-generated commit messages as well as human-authored ones.
- Choose the commit type by intent and the scope by affected area. Distinguish
  application changes from documentation, repository tooling, builds, and CI.
- Keep unrelated changes separate and preserve existing contributor work.
- Commit one logical change at a time, as described in *Commit size* in
  CONTRIBUTING.md. Keep application code, generated or scraped data, scripts, guides and
  OpenSpec artifacts in separate commits, and stage explicit paths when the working tree
  is shared with other agents.
- These conventions do not authorize committing, pushing, or rewriting history;
  perform those actions only when requested.
- Each pull request adds a note in `.changeset` ([format](.changeset/README.md)), in English and Portuguese. A push on
  `main` with a new note makes a release. Use `release: none` when users see no change.
- **GameNode Desktop is not ready for 1.0.0.** Every release stays 0.x until the maintainer decides otherwise. Never use
  `release: major`, and use `release: minor` for a breaking change.

## Specification changes

- The OpenSpec specifications must always be up to date with the code. When a change alters behaviour that a
  specification describes, or adds behaviour, update the specifications in the same pull request.
- A small change edits the main spec in `openspec/specs` directly. When there is a change in `openspec/changes`, keep its proposal,
  design, delta specs and tasks consistent with the main specs. Report the files changed.
- A specification says what the user can do and see. Do not put colours, sizes, tokens or Figma nodes in it: they are in DESIGN.md.

## Architecture guardrails (Blood)

Read [docs/development.md](docs/development.md) for the build steps and the package map, and
[DESIGN.md](DESIGN.md) before you change a screen. Its
rules have a reason, and the rest describes the present app. When a rule there or here works against the user of the app, say so
and propose a change; do not follow it in silence.

- **Run Blood through `scripts/gnb`**, never at the repository root:
  `scripts/gnb check|test|build <package>`.
- **UI and engine**: the screens (`gn.views`) know only `gn.contract`: they draw a `Snapshot` and send a
  `Command`. No file, network, database or image work in `draw` or `on`.
- **Engine state** changes only in `Core.handle`, which does no I/O. Workers do the I/O and answer with a
  message. Workers end when they have no work, so that an app in the tray stays small.
- **Memory** is a feature. Compare with the table in docs/development.md when you change the engine, the
  picture loading or `vendor/ui`.
- **The database** is relational (`packages/store/schema.blood`; its header has the rules). A new thing to keep
  is a table or a column with a new migration, a case of `gn.store.Change` and a round trip in
  `store_tests.blood`. Do not keep JSON or lists in a column. Never save after a read that failed.
- **Stores are plugins**: separate programs in `packages/plugin_*`, described by `plugin.json`
  ([docs/plugins.md](docs/plugins.md)). No store name, address or rule belongs in the engine, the contract or
  the screens. A new need of a store is a field of the manifest or a message, not a condition in the core.
- **Our code is Blood**, plugins, SDK and repository tasks too (`packages/devtool`, started by `scripts/gnb`). Do not
  add Python, Node or other scripts. The protocol stays open to plugins in other languages.
- **Controls** come from `gn.uikit`: buttons, inputs, menus, `modal`, `confirm`. Do not build focus, Escape or
  layer behaviour again. Colours, radii and shadows come from `packages/uikit/theme.blood`,
  and motion from `packages/uikit/motion.blood`. When something is missing, add it there.
- **Texts** are in `packages/i18n/texts.json`, in English and Portuguese. **Icons** are in
  `packages/uikit/icons.json`. Run `scripts/gnb texts` or `scripts/gnb icons` after a change.
- **`vendor/ui`** is Blood's own package with our changes. Record each change in `vendor/ui/PATCHES.md`.
- Never log tokens, cookies, credentials or request headers.

## Checks

```sh
export LD_LIBRARY_PATH=$PWD/dist/dev/lib       # for packages that link the UI
scripts/gnb test gn.engine                     # the package that you changed
scripts/gnb check gamenode                     # the whole program
scripts/gnb plugin-test                        # after a change to plugins, their host or the SDK
scripts/gnb texts --check
scripts/gnb icons --check
```

`scripts/gnb build gn.demo --dev` builds every screen with fictional data. Tests use temporary folders
and local servers, never real accounts.

A cross-build shows only that the Windows program compiles. Record native runs in
[docs/windows-verification.md](docs/windows-verification.md), and do not claim a check that was not run.

## Compute and agent workflow

Each `blood test` or `blood build` process uses roughly 1.3–3.4 GB of RAM and spawns parallel LLVM
workers. Running too many builds at once saturates CPU, triggers OOMs on zero-swap hosts, causes
flaky test timeouts, and wastes model quota.

- **Use `-k` in the inner loop**: iterate with `scripts/gnb test <pkg> -k "<name>"`. Run the full
  package test suite and `scripts/gnb check gamenode` once before finishing, not after every edit.
- **Cap concurrent heavy subagents**: run at most 2–3 subagents that compile or run tests at the
  same time, and run timing benchmarks serially on an otherwise idle host. Keep additional parallel
  subagents read-only.
- **Isolate linked worktrees**: set `GNB_VIEWS="$HOME/.cache/gamenode-blood/views-$(basename "$PWD")"`
  in linked git worktrees so concurrent sessions do not overwrite each other's synced views and
  invalidate Blood's incremental cache.
- **Avoid duplicate runs**: do not re-run the same full test or benchmark suite in both a subagent
  and the parent coordinator when the code has not changed.
- **Clean up worktrees and caches**: remove temporary git worktrees and `/tmp` build scratch folders
  after finishing, and run `scripts/gnb gc` periodically to reclaim stale views and Blood objects.
