# Releases and updates

The app looks for a new version, downloads it and installs it. This page has the steps for the person who makes a
release.

A release on GitHub has these files:

| File | Made by |
|---|---|
| `GameNode-Desktop-Setup-VERSION.exe` | `scripts/gnb stage --windows --release --archive` |
| `GameNode-Desktop-VERSION.msi`: the setup program as a package for Windows Installer | the same command |
| `GameNode-Desktop-x86_64.AppImage` | `scripts/gnb stage --release --archive` |
| `update.json`: the version, the date, the notes, and the name, size and SHA-256 of the setup program and the AppImage | `scripts/gnb release-info` |
| `update.json.sig`: its Ed25519 signature | `scripts/gnb release-info` |
| `SHA256SUMS.txt`, for people | `.github/workflows/release.yml` |

The app reads `https://github.com/game-node-app/game-node-desktop/releases/latest/download/update.json`. GitHub
gives the files of the release that has the mark *Latest*. A draft and a pre-release are never the latest one.

## Once: make the key

The app accepts an update only with a signature from your key. **Until a public key is in the source, the update is
off**: the app asks nothing, and *Settings > About* says that this copy does not update itself. A copy that went out
without a key can never update itself, so do this before the first public release. The workflow stops with a
message while `update_keys.blood` has no public key or the environment `release` has no `GAMENODE_UPDATE_KEY`.

1. Make the key pair in a folder outside the repository:

   ```sh
   scripts/gnb release-key ~/gamenode-keys/update-key.json
   ```

   The file has the private key, and only your user can read it. The task prints only the public key. It never
   writes over a file.
2. Put the public key in `packages/gamenode/update_keys.blood`, as the first of the two texts, and commit that file:

   ```blood
   pub const UPDATE_KEYS: [str; 2] = ["THE PUBLIC KEY", ""]
   ```
3. Keep a copy of the private key in a safe place that is not this computer, for example a password manager.
   **Never commit it, and never put it in a chat or a log.** Who has it can give every user a program.
4. On GitHub, open *Settings > Environments*, make the environment `release`, let only the branch `main` use it, and
   add the secret `GAMENODE_UPDATE_KEY` with the whole text of the key file. For example:

   ```sh
   gh secret set GAMENODE_UPDATE_KEY --env release < ~/gamenode-keys/update-key.json
   ```

### Another key

The app accepts two public keys. To change the key while the old one is still good:

1. Make the new key, and put its public key in the second place of `UPDATE_KEYS`.
2. Make a release that is signed with the **old** key. Copies that install it accept both keys.
3. Wait until most users have that release. Then sign with the new key, and put the new public key in the first
   place and `""` in the second one.

A user who still has a version from before step 2 reads that the update is not signed by GameNode, and must install the new
version by hand.

### When the key is lost or stolen

- **Lost, with a second key in the app**: sign with the second key.
- **Lost, with no other key**: installed copies cannot update themselves any more. Make a new key, make a release
  with its public key, and ask the users to install it by hand from the release page.
- **Stolen**: a signature is not enough to reach the users, because the files must also be on the release page.
  Look at the releases and at who can change them. Then replace the key in the way above, as soon as possible.

## Optional: a certificate for Windows

Without a code signature, Windows SmartScreen shows a warning. This signature and the one of the update are
different things, and the update works without a certificate.

`GNB_SIGN` is a shell command that signs one file. `scripts/gnb stage --windows` runs it for each program of the app,
for the uninstaller and at the end for the setup program, with the path as the last word, and prints
`signed PATH`. An error stops the build. Without the variable nothing changes.

The command must change the file in its place. `osslsigncode` writes another file, so it needs a small script, whose
path is then the value of `GNB_SIGN`:

```sh
#!/bin/sh
set -e
osslsigncode sign -pkcs12 "$CERTIFICATE" -readpass "$PASSWORD_FILE" -h sha256 \
    -ts http://timestamp.digicert.com -in "$1" -out "$1.signed"
mv "$1.signed" "$1"
```

Do not write a password in the command. On GitHub, the secret is `GAMENODE_SIGN_COMMAND` in the environment
`release`, and the variable `SIGN_WINDOWS` of the repository must be `true`. The computer there must also have the signing
program.

`stage --archive` signs the .msi too. The setup program has its package at its end, and a signature comes after that. The setup program finds the package
in front of the signature. No real certificate was used yet to check this.

## Each release

A push on `main` makes the release. Nobody changes the version by hand.

1. Each pull request adds a note in `.changeset`, in English and Portuguese, with the size of the change: `patch`, `minor`,
   `major`, or `none` for no release. Before 1.0, a breaking change uses `minor`; `major` is refused while the last release
   is 0.x. [.changeset/README.md](../.changeset/README.md) has the format, and the CI stops
   without a note. To check it: `scripts/gnb change-check origin/main`.
2. After the merge, the workflow `Release` runs the tests. `scripts/gnb release-plan` takes the notes that the last release
   did not have, and raises its version by the largest of them. With only `none`, it stops there.
3. It builds the three files, signs the update information, and publishes the release as *Latest*. The page has the notes, the
   pull requests ("What's Changed") and the files. The app shows the notes under "What is new". The installed copies find
   the release in a day.

While the environment `release` has a required reviewer, step 3 waits before the signature until that person approves the run.

The first release has the version in `packages/devtool/stage.blood` and the notes in `release-notes/`. After that, the version
and the notes of a release are only in the commit of its tag, such as `v0.2.0`; `main` keeps the first ones. So a build
from `main` says that it is the first version.

A release that failed loses nothing: run the failed jobs again, or let the next push take its notes. A manual start of the
workflow only rehearses the build.

Do not change a file of a release: the app refuses a file that is not the one in `update.json`. When a
release is bad, make a new one with a higher version. Without a new one, remove the bad release: then the one
before it is the latest, and the app offers nothing.

### The same on your computer

```sh
export SOURCE_DATE_EPOCH=$(git log -1 --format=%ct)      # the date of the commit in the files
scripts/gnb stage --release --archive
scripts/gnb stage --windows --release --archive          # GNB_SIGN signs, when it is there
scripts/gnb release-info --key ~/gamenode-keys/update-key.json
```

The .AppImage needs `mksquashfs` (package `squashfs-tools`), and the .msi needs `wixl` and `msibuild` (packages `wixl` and
`msitools`). Without the last two, `stage` says so and makes only the setup program; `GNB_MSI=1` makes that an error.

`release-info` needs the setup program and the AppImage in `dist/`. It stops when a file or a note is missing, or when the public key of
this private key is not in `update_keys.blood`. The key never goes on the command line. It comes from one of these:

| Source | Contents |
|---|---|
| `--key FILE` | The path of the key file |
| `GNB_UPDATE_KEY_FILE` | The path of the key file |
| `GNB_UPDATE_KEY` | The text of the key file |

Then put the two files of `dist/`, `dist/update.json` and `dist/update.json.sig` in the release.

## What the app does

- It looks five minutes after its start and then once a day, when *Check for updates automatically* is on, and with
  the button in *Settings > About*. The request has only the name and the version of the app.
- It checks the signature first, and then reads the description. The file must have the size and the SHA-256 of the
  description. The app checks them again right before the file runs, in a folder that only this user can open.
- While a game runs, it shows nothing and starts nothing.
- **Windows**: it starts the setup program with `--update --dir FOLDER`. That closes the app, replaces the files and opens
  the app again. When something fails, the old files come back, and a window says why.
- **Linux**: it puts the new AppImage in the place of the old one, with the same name, and asks for a restart. A folder
  that the user cannot write gives an error, and the old file stays.
- A copy that is not installed (a build, or on Linux not an AppImage) gets only a button for the release page.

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
