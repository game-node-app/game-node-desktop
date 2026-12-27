# Notes of changes

Each pull request adds one file here with any name, such as `faster-scan.md`. A push on `main` with a new note makes a
nightly build, and the weekly stable release takes the notes since the last stable tag: see
[docs/releasing.md](../docs/releasing.md).

```text
---
release: minor
---

en: You can now sort the library by size.
pt: Agora você pode ordenar a biblioteca por tamanho.
```

- `release` is `patch` for a fix, `minor` for something new, and `major` for a change that breaks something. **The app is not
  ready for 1.0.0, and only the maintainer decides when it is. Until then, use `minor` for a breaking change**: `major` would release 1.0.0, and `change-check` and `release-plan` refuse
  it while the last stable tag is 0.x.
- Use one or more pairs of an `en:` line and a `pt:` line. The app and the release page show them, so write for the
  person who uses the app.
- Use `release: none` for a change that needs no release, such as documentation or CI. Free text can come after it.
- Do not change or delete an old file. A release takes only the files that the release before it did not have.
