# Releases and updates

The app looks for a new version, downloads it and installs it. This page has the steps for the person who makes a
release.

There are two channels, chosen in *Settings > About*:

- **Stable** (the default) reads `https://github.com/game-node-app/game-node-desktop/releases/latest/download/update.json`.
  GitHub gives the files of the release that has the mark *Latest*. A draft and a pre-release are never the latest one.
- **Nightly** reads `https://github.com/game-node-app/game-node-desktop/releases/download/nightly/update.json`, the rolling
  pre-release with the tag `nightly`. A push on `main` builds it automatically after the tests pass. Its version is
  `X.Y.Z-nightly.STAMP`, a pre-release of the next stable version, and its signature uses both its own Ed25519 key pair
  (`NIGHTLY_UPDATE_KEYS`) and the nightly domain, so a stable app never accepts a nightly manifest and a nightly key
  compromise can never sign stable updates.

A stable release on GitHub has these files:

| File | Made by |
|---|---|
| `GameNode-Desktop-Setup-VERSION.exe` | `scripts/gnb stage --windows --release --archive` (or `--with-setup` + `scripts/gnb sign-windows`) |
| `GameNode-Desktop-VERSION.msi`: the setup program as a package for Windows Installer | the same command |
| `GameNode-Desktop-x86_64.AppImage` | `scripts/gnb stage --release --archive` |
| `GameNode-Desktop-VERSION-amd64.deb` and `GameNode-Desktop-VERSION-x86_64.rpm`: the same app for the package manager | the same command |
| `update.json`: the version, the date, the notes, and the name, size and SHA-256 of the setup program, the AppImage, the .deb and the .rpm | `scripts/gnb release-info --channel stable` |
| `update.json.sig`: its Ed25519 signature | `scripts/gnb release-info --channel stable` |
| `SHA256SUMS.txt`, covering all installers (including `.msi`) and update metadata | `.github/workflows/release.yml` |
| `SHA256SUMS.txt.sig`: Ed25519 signature over `SHA256SUMS.txt` (domain `GameNode/release-checksums/v1\0` or `...\0nightly`) | `scripts/gnb release-sign-sums` |

A nightly release has the same files with the nightly version in the names of the setup program, the .msi, the .deb, the
.rpm and the AppImage (`GameNode-Desktop-VERSION-x86_64.AppImage`). Each nightly version has its own file name, so a download of an
older nightly is not replaced while it runs.

## Once: make the keys

The app accepts an update only with a signature from the public key of its channel. Stable (`UPDATE_KEYS`) and nightly
(`NIGHTLY_UPDATE_KEYS`) use **separate Ed25519 key pairs and separate GitHub environments**, so the automated nightly
workflow has no access to the stable signing key. **Until a channel has a public key in the source, updates on that
channel are off**: the app sends no request, and *Settings > About* says that this copy does not update itself. A copy
that went out without a key for its channel can never update itself on that channel, so configure both keys before
publishing releases. `scripts/gnb release-check` refuses missing keys, invalid base64 keys, or any key shared between
`UPDATE_KEYS` and `NIGHTLY_UPDATE_KEYS`.

1. Make two separate key pairs in a folder outside the repository:

   ```sh
   scripts/gnb release-key ~/gamenode-keys/update-key.json
   scripts/gnb release-key ~/gamenode-keys/nightly-update-key.json
   ```

   Each file has the private key, and only your user can read it. The task prints only the public key. It never
   writes over a file.
2. Put the stable public key in `UPDATE_KEYS` and the nightly public key in `NIGHTLY_UPDATE_KEYS` inside
   `packages/gamenode/update_keys.blood`, and commit that file:

   ```blood
   pub const UPDATE_KEYS: [str; 2] = ["THE STABLE PUBLIC KEY", ""]
   pub const NIGHTLY_UPDATE_KEYS: [str; 2] = ["THE NIGHTLY PUBLIC KEY", ""]
   ```
3. Keep copies of the private keys in a safe place that is not this computer, for example a password manager.
   **Never commit them, and never put them in a chat or a log.** Who has a channel's private key can sign updates for
   users on that channel.
4. On GitHub, open *Settings > Environments* and create two environments, both restricted to the `main` branch:
   - Environment `release` (for stable releases; may require a maintainer reviewer): add secret `GAMENODE_UPDATE_KEY`
     with the contents of `update-key.json`.
   - Environment `nightly` (for automatic nightly builds on `main`, without required reviewers): add secret
     `GAMENODE_NIGHTLY_UPDATE_KEY` with the contents of `nightly-update-key.json`.

   For example:

   ```sh
   gh secret set GAMENODE_UPDATE_KEY --env release < ~/gamenode-keys/update-key.json
   gh secret set GAMENODE_NIGHTLY_UPDATE_KEY --env nightly < ~/gamenode-keys/nightly-update-key.json
   ```

### Rotating a key

Each channel accepts two public keys (`UPDATE_KEYS` for stable, `NIGHTLY_UPDATE_KEYS` for nightly). To rotate a channel's
key while the old one is still good:

1. Generate the new key with `scripts/gnb release-key` and put its public key in the second slot of that channel's
   array (`UPDATE_KEYS` or `NIGHTLY_UPDATE_KEYS`).
2. Publish a release on that channel signed with the **old** key. Copies that install it accept both keys.
3. Wait until most users on that channel have that release. Then replace the GitHub environment secret
   (`GAMENODE_UPDATE_KEY` in `release`, or `GAMENODE_NIGHTLY_UPDATE_KEY` in `nightly`) with the new private key, and
   move the new public key to the first slot with `""` in the second slot.

A user who still has a version from before step 2 reads that the update is not signed by GameNode, and must install the new
version by hand.

### When a key is lost or stolen

- **Lost, with a second key in the app**: sign with the second key of that channel.
- **Lost, with no other key**: installed copies on that channel cannot update themselves any more. Make a new key,
  publish a release with its public key, and ask users to install it by hand from the release page.
- **Stolen**: a signature is not enough to reach users, because the files must also be on the release page.
  Inspect the releases and who can change them. If only the nightly key was exposed, stable updates remain isolated and
  unaffected. Replace the affected channel's key using the steps above as soon as possible.

## Optional: a certificate for Windows

Without a code signature, Windows SmartScreen shows a warning. This signature and the Ed25519 update signature are
different things, and the update works without a certificate.

`GNB_SIGN` is a shell command that signs one file. **Never expose `GNB_SIGN` during compilation or `scripts/gnb stage`**:
`stage` refuses to run when `GNB_SIGN` is set. Instead, stage first without signing credentials, and then run
`scripts/gnb sign-windows` in a separate step or CI job:

```sh
scripts/gnb stage --windows --release --with-setup
GNB_SIGN=/path/to/sign-file.sh GNB_MSI=1 scripts/gnb sign-windows
```

`sign-windows` never invokes the compiler; it signs each staged Windows binary, signs `uninstall.exe`, packs and signs
`GameNode-Desktop-Setup-VERSION.exe`, and builds and signs `GameNode-Desktop-VERSION.msi`, printing `signed PATH` for
each file.

The signing command must change the file in its place. `osslsigncode` writes another file, so it needs a small script,
whose path is then the value of `GNB_SIGN`:

```sh
#!/bin/sh
set -e
osslsigncode sign -pkcs12 "$CERTIFICATE" -readpass "$PASSWORD_FILE" -h sha256 \
    -ts http://timestamp.digicert.com -in "$1" -out "$1.signed"
mv "$1.signed" "$1"
```

Do not write a password in the command. On GitHub, set `GAMENODE_SIGN_COMMAND` in the `release` environment (and
optionally in `nightly` if nightly Windows installers should also be signed), and set the repository variable
`SIGN_WINDOWS` to `true`. In both workflows, the `build` job runs with no GitHub environment, and its only secret is the repository secret
`GAMENODE_GOOGLE_SECRET`, which each copy of the app has ([cloud-saves.md](cloud-saves.md)); only the
dedicated `sign-windows` job receives `GAMENODE_SIGN_COMMAND` after tests pass.

The setup program has its package at its end, and a signature comes after that. The setup program finds the package
in front of the signature. No real certificate was used yet to check this.

## The Google client

`GAMENODE_GOOGLE_SECRET` is a secret of the repository, not of an environment. Without it, both workflows stop at "Look for the Google
client in the package" in this repository; a fork makes packages without saves in Google Drive. `release-plan` refuses a changed
`CLIENT_ID`, because users would lose sight of their files. [cloud-saves.md](cloud-saves.md#the-google-client-of-a-build) has the steps.

## Each release

Nobody changes the version by hand.

1. Each pull request adds a note in `.changeset`, in English and Portuguese, with the size of the change: `patch`, `minor`,
   `major`, or `none` for no release. While the app is 0.x, a breaking change is `minor`; `major` would release 1.0.0 and
   is refused by `change-check` and `release-plan` until the last stable tag is 1.0.0 or later.
   [.changeset/README.md](../.changeset/README.md) has the format, and the CI stops without a note. To check it:
   `scripts/gnb change-check origin/main`.
2. Every push on `main` starts the workflow `Nightly`. It runs the tests, `scripts/gnb release-plan --nightly` takes the
   notes since the last stable tag and makes the nightly version, then it builds the five files, signs the update
   information with the nightly domain, and updates the rolling `nightly` pre-release. The `nightly` tag moves only after
   every file is there.
3. Every Monday at 09:00 UTC, and when a maintainer starts `Release` with `publish` on, the stable workflow takes the commit
   of the `nightly` tag, runs the tests, and `scripts/gnb release-plan` takes the notes that the last stable tag did not
   have and raises its version by the largest of them. With only `none`, it stops there. It builds the five files, signs
   the update information with the stable domain, and publishes the release as *Latest*. The page has the notes, the pull
   requests ("What's Changed") and the files. The app shows the notes under "What is new". The installed copies find the
   release in a day.

A manual start of `Release` without `publish` only rehearses the build: it makes no release and uses no secret but the one of the Google client. An
emergency stable release is `gh workflow run release.yml -f publish=true`.

`Nightly` uses the `nightly` environment and `Release` uses the `release` environment, so you can require a reviewer on
`release` for stable publishes while keeping `nightly` automatic on `main`.

The first release has the version in `packages/devtool/stage.blood` and the notes in `release-notes/`. After that, the version
and the notes of a stable release are only in the commit of its tag, such as `v0.2.0`; `main` keeps the first ones. So a build
from `main` says that it is the first version. A nightly build takes its version from `GNB_VERSION` and does not change the
source.

A release that failed loses nothing: run the failed jobs again, or let the next push take its notes.

Switching from nightly back to stable works when the stable version is newer than the installed nightly. While the
installed nightly is newer than the latest stable, the app says it is up to date and the user can install stable by hand
from the release page; the app never installs an older version.

Do not change a file of a release: the app refuses a file that is not the one in `update.json`. When a
release is bad, make a new one with a higher version. Without a new one, remove the bad release: then the one
before it is the latest, and the app offers nothing.

### The same on your computer

```sh
export SOURCE_DATE_EPOCH=$(git log -1 --format=%ct)      # the date of the commit in the files
scripts/gnb stage --release --archive
scripts/gnb stage --windows --release --with-setup       # never pass GNB_SIGN here
GNB_SIGN=/path/to/sign.sh GNB_MSI=1 scripts/gnb sign-windows  # omit if unsigned (use --archive above)
scripts/gnb release-info --channel stable --key ~/gamenode-keys/update-key.json
(cd dist && sha256sum GameNode-Desktop-* update.json update.json.sig > SHA256SUMS.txt)
scripts/gnb release-sign-sums --channel stable --key ~/gamenode-keys/update-key.json dist/SHA256SUMS.txt
```

For a nightly, set `GNB_VERSION` and make the notes with `scripts/gnb release-plan --nightly` (or set
`GNB_NIGHTLY_STAMP`), then pass `--channel nightly` and the nightly key (`nightly-update-key.json`) to `release-info`
and `release-sign-sums`. The workflow files in `.github/workflows/` show both paths.

The .AppImage needs `mksquashfs` (package `squashfs-tools`), and the .msi needs `wixl` and `msibuild` (packages `wixl` and
`msitools`). Without the last two, `stage` says so and makes only the setup program; `GNB_MSI=1` makes that an error.

`stage` downloads [nfpm](https://nfpm.goreleaser.com) for the .deb and the .rpm and checks its SHA-256. `packaging/linux/nfpm.yaml` has
their names, files and dependencies. When a program of the app needs a new library, add it there for both. A nightly
`X.Y.Z-nightly.STAMP` becomes `X.Y.Z~nightly.STAMP`, which dpkg and rpm put before `X.Y.Z`. The packages have no signature of
their own; `SHA256SUMS.txt` and `update.json` cover them.

`release-info` needs the setup program, the AppImage, the .deb and the .rpm in `dist/`. It stops when a file or a note is missing, or when the public key of
this private key is not in `update_keys.blood`. The key never goes on the command line. It comes from one of these:

| Source | Contents |
|---|---|
| `--key FILE` | The path of the key file |
| `GNB_UPDATE_KEY_FILE` | The path of the key file |
| `GNB_UPDATE_KEY` | The text of the key file |

Then put the files of `dist/`, `dist/update.json` and `dist/update.json.sig` in the release. `--channel` is `stable`
or `nightly`; the signature domain follows the channel, and the default is `stable`.

## What the app does

- It looks five minutes after its start and then once a day, when *Check for updates automatically* is on, and with
  the button in *Settings > About*. The request has only the name and the version of the app. The channel in
  *Settings > About* chooses the feed and signature domain; changing it clears the old offer and checks again.
- It checks the signature first, and then reads the description. The file must have the size and the SHA-256 of the
  description. The app checks them again right before the file runs, in a folder that only this user can open.
- While a game runs, it shows nothing and starts nothing.
- **Windows**: it starts the setup program with `--update --dir FOLDER`. That closes the app, replaces the files and opens
  the app again. When something fails, the old files come back, and a window says why.
- **Linux**: it puts the new AppImage in the place of the old one, with the same name, and asks for a restart. A folder
  that the user cannot write gives an error, and the old file stays.
- **Linux, from a .deb or a .rpm**: `/opt/gamenode/package.txt` says which one. The app starts itself with `pkexec` as
  `gamenode --install-package CHANNEL FOLDER`, and the system asks for the password of an administrator
  (`packaging/linux/app.gamenode.desktop.policy`). The process of root does not trust the first one: it copies the package to a folder of root,
  checks the signature, that the version is newer, the size and the SHA-256 again, and then runs `apt-get` or `dnf`. Without a
  password the file stays, and *Install now* asks again.
- A copy that the app cannot replace (a build, or a package on a system without `pkexec`, `apt-get` or `dnf`) gets only a button for the
  release page.

The .msi has the setup program inside and runs it with `--quiet` for the present user. So the app of both files is the
same: it updates itself with the setup program, and has one line in "Installed apps". A company can install it with
`msiexec /i FILE /qn` and remove it with `msiexec /x FILE /qn`. It needs no administrator.

To try it without a release, serve a folder with the four files and start an installed copy with `GAMENODE_UPDATE_URL`:

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory FOLDER
GAMENODE_UPDATE_URL=http://127.0.0.1:8000 gamenode
```

The signature code is Blood's own Ed25519, the same as for the packages of plugins. It had no independent audit. The
app has only public values in it; the private key is used only by `release-info`.
