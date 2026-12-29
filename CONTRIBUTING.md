# Contributing

These conventions apply to developers and AI agents contributing to GameNode Desktop.

## Build

The app is written in [Blood](https://github.com/anomalyco/blood). You need Linux, Blood 0.0.26 and
[some system packages](docs/development.md#build-and-run). The Windows program is built from Linux too.

```sh
scripts/gnb deps        # once; add --windows-sdk to build for Windows
scripts/gnb stage       # dist/linux/GameNode; add --windows for dist/windows/GameNode
scripts/gnb stage --release --archive    # the .AppImage, .deb and .rpm; with --windows, the .exe and the .msi
```

[Check and test](docs/development.md#check-and-test) has the checks to run before you send a change.

## Documents

- [Development](docs/development.md): build, checks and the map of the packages
- [Design](DESIGN.md): read it before you change a screen
- [Plugins](docs/plugins.md): how stores work, and how to write a plugin
- [Emulators](docs/emulators.md): how to add a console or an emulator
- [Windows games on Linux](docs/proton.md)
- [Offline](docs/offline.md)
- [Privacy](docs/privacy.md): update it when a change sends something new from the computer
- [Releases and updates](docs/releasing.md)
- What was run on [Windows](docs/windows-verification.md) and on [Linux](docs/linux-verification.md)

## Pictures of the README

The pictures in `docs/images` (English) and `docs/images/pt-BR` (Portuguese) show the app with a real library, real covers and
real play time. Do not use the fictional games of `gn.demo` there. Use only a library whose owner agrees, and look for an e-mail
address or a private name before you commit a picture. Keep `README.md` and `README.pt-BR.md` the same in content.

## Commit messages

Use Conventional Commits:

```text
type(scope): imperative summary
```

- Write messages in English, matching the existing history.
- Use a lowercase type and scope. The scope identifies the affected area; omit it only
  when no single area is appropriate.
- Keep the subject concise (prefer 50 characters, at most 72), with no trailing period.
- Use an imperative summary: `add`, `fix`, `remove`, not `added` or `adds`.
- Add a body when the motivation, compatibility impact, or migration instructions are
  not obvious. Explain why rather than repeating the diff.
- Mark breaking changes with `!` before the colon and explain them in a
  `BREAKING CHANGE:` footer. Reference relevant issues when applicable (`Refs #123`
  or `Closes #123`).

### Types

| Type | Purpose | Example |
| --- | --- | --- |
| `feat` | Application functionality | `feat(library): add provider filter` |
| `fix` | Application bug fix | `fix(auth): handle expired sessions` |
| `docs` | Documentation and guides | `docs(linux): explain URI registration` |
| `chore` | Repository maintenance and collaboration tooling | `chore(github): add bug report template` |
| `build` | Build system, packaging, and dependencies | `build(blood): update the ui package` |
| `ci` | Continuous integration workflows | `ci(github): run package tests` |
| `test` | Tests and test fixtures | `test(auth): cover rejected callbacks` |
| `refactor` | Code restructuring without behavior changes | `refactor(core): simplify matching` |
| `perf` | Performance improvements | `perf(library): reduce snapshot allocations` |
| `style` | Formatting-only changes, not UI behavior or appearance | `style(core): align comments` |
| `revert` | Reverting a previous change | `revert(auth): revert callback change` |

Choose the type by intent, not by the file extension. An issue template is
`chore(github)`, not an application `feat` or a documentation guide. A user-visible
UI fix is `fix`, not `style`. Tests included with a feature or fix do not require a
separate `test` commit.

### Scopes and change boundaries

Prefer existing, recognizable areas: `auth`, `library`, `providers`, `core`,
`platform`, `api`, `ui`, `linux`, `windows`, `deps`, `github`, or `openspec`.
Use a more specific scope when useful; this is a starting vocabulary, not a closed list.

Keep unrelated changes in separate commits. Do not mix an issue template or a guide
with application behavior changes solely because they were edited in the same session.
For related multi-area changes, choose the main area or omit the scope.
Do not rewrite existing history just to enforce this convention.

### Commit size

A commit holds one logical change that a reviewer can read, revert or bisect on its own.

- Split by kind of change. Application code (with its tests and translations), generated or
  scraped data, the scripts that produce that data, documentation guides and OpenSpec
  artifacts each go in their own commit. A data refresh may travel with the script change
  that produced it when the refresh is the point of the commit.
- Generated data belongs in its own commit, and its body names the command that regenerates
  it, so a reviewer can skip the data and check the command instead.
- When a commit touches more than about 20 files or 1,000 changed lines, not counting
  generated data and lockfiles, check whether it splits into steps that each build and
  pass their tests. When it does not, say why in the body.
- Each commit should build and pass the tests that cover it; do not leave a step that only
  compiles together with the next one.
- When several people or agents share a working tree, stage explicit paths instead of
  `git add -A` or `git commit -a`, so nobody else's work lands in your commit.

### Release notes

Each pull request adds a note in `.changeset`, because a push on `main` makes a nightly build and the weekly stable release
takes the notes since the last stable tag. Use `release: none` for a change that users do not see. While the app is
0.x, a breaking change uses `release: minor`; `release: major` is refused until the last stable tag is 1.0.0 or later.
[.changeset/README.md](.changeset/README.md) has the format.

Examples of filtering history:

```sh
git log --oneline --grep='^chore(github):'
git log --oneline --grep='^docs'
```
