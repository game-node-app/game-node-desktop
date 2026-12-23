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

## Specification changes

- When an instruction appears to change an OpenSpec specification, state the
  interpretation and ask before editing specs, unless the user already asked
  for the update. Once authorized, keep the proposal, design, delta and main
  specs and tasks consistent, and report the files changed.

## Architecture guardrails (Blood)

Read [docs/development.md](docs/development.md) for the build steps and the package map, and
[DESIGN.md](DESIGN.md) before you change a screen.

- **Run Blood through `scripts/gnb`**, never at the repository root:
  `scripts/gnb check|test|build <package>`.
- **UI and engine**: the screens (`gn.views`) know only `gn.contract`: they draw a `Snapshot` and send a
  `Command`. No file, network, database or image work in `draw` or `on`.
- **Engine state** changes only in `Core.handle`, which does no I/O. Workers do the I/O and answer with a
  message. Workers end when they have no work, so that an app in the tray stays small.
- **Memory** is a feature. Compare with the table in docs/development.md when you change the engine, the
  picture loading or `vendor/ui`.
- **Stores are plugins**: separate programs in `packages/plugin_*`, described by `plugin.json`
  ([docs/plugins.md](docs/plugins.md)). No store name, address or rule belongs in the engine, the contract or
  the screens. A new need of a store is a field of the manifest or a message, not a condition in the core.
- **Our code is Blood**, plugins and SDK too. The protocol stays open to plugins in other languages.
- **Controls** come from `gn.uikit`: buttons, inputs, menus, `modal`, `confirm`. Do not build focus, Escape or
  layer behaviour again. Colours, radii and shadows come from `packages/uikit/theme.blood`.
- **Texts** are in `packages/i18n/texts.json`, in English and Portuguese. **Icons** are in
  `packages/uikit/icons.json`. Run the generator in `scripts/` after a change.
- **`vendor/ui`** is Blood's own package with our changes. Record each change in `vendor/ui/PATCHES.md`.
- Never log tokens, cookies, credentials or request headers.

## Checks

```sh
export LD_LIBRARY_PATH=$PWD/dist/dev/lib       # for packages that link the UI
scripts/gnb test gn.engine                     # the package that you changed
scripts/gnb check gamenode                     # the whole program
scripts/plugin-test                            # after a change to plugins, their host or the SDK
node scripts/generate-i18n.mjs --check
python3 scripts/generate-icons.py --check
```

`scripts/gnb build gn.demo --dev` builds every screen with fictional data. `scripts/net-test` runs the network
tests against a local server. Tests use temporary folders and local servers, never real accounts.

A cross-build shows only that the Windows program compiles. Record native runs in
[docs/windows-verification.md](docs/windows-verification.md), and do not claim a check that was not run.
