# Design

## Context

See proposal.md for the reason. The design builds on D7 of `run-windows-games-with-proton`: what a version folder is, and the
manifest field `compat_folders`, in which `install` marks the folders where the app may write.

Facts of 2026-12-27:

| Source | Repository | File | Size |
| --- | --- | --- | --- |
| GE-Proton | `GloriousEggroll/proton-ge-custom` | `GE-Proton11-20-x86_64.tar.gz` | 599 MB |
| Proton-CachyOS | `CachyOS/proton-cachyos` | `proton-cachyos-11.0-20261204-slr-x86_64.tar.xz` | 350 MB |

GitHub gives a SHA-256 (`digest`) for each file. Parts that exist: `fetch` and `from_github` for releases (`toolwork.blood`),
the download with progress and Cancel and the hash in small parts (`updatework.blood`). `sha_of` and the ZIP reader load
the whole file into memory, so they are not for files of this size.

## Goals / Non-Goals

**Goals:** a stopped or failed installation never leaves a folder that Steam or umu takes for a version; memory does not grow with the
size of the download.

**Non-Goals:** a store of all compatibility tools. A source is a row of data, so more can follow.

## Decisions

### D1. The folder of Steam, else our own

The user decided that the manager also serves Steam. The target is the first `compat_folders` entry with `install` whose store root exists;
for native Steam this is `~/.local/share/Steam/compatibilitytools.d`, which umu also searches. Without one it is
`<data>/proton`, which the list always searches. The app does not make a Steam folder when Steam is not there.

With several such roots, for example native and Flatpak Steam, the page has a choice of the folder; the first is preset. The Steam in a
Flatpak cannot see the folder of the native one, so a copy is made only where the user asks.

The name in the texts ("Restart Steam to see it") comes from the manifest of the store. The engine has no store name.

### D2. Sources are data

`gn.proton` has a table: id, name, repository, page, licence, and which file of a release to take (prefix, ending, words that exclude). Older
GE-Proton releases have no `-x86_64` in the name; the rule takes both and never `aarch64`. A release without exactly one fitting file, or without a digest,
is not offered. This leaves out old releases, which had no digest; the page of the project is linked for them.

The list is read when the page opens, at most once in ten minutes, 20 releases of each source, and stays in memory only. GitHub allows 60
questions in an hour without a sign-in; a refusal for this reason has its own text.

### D3. An installation

One runs at a time; others wait in the order of the clicks. In a worker:

1. Check the room: free space of at least five times the download, as `has_room` does.
2. Make `<target>/.gamenode-<random>/`, in the target so that the last step is a rename in one file system. Steam looks only one level
   deep for `compatibilitytool.vdf`, and the version is one level further, so it does not see it.
3. Download to a file there, with a limit of the size that the release says and no short total time limit: a time without new bytes ends it.
4. Compare the size and the SHA-256, read in parts.
5. List the archive with `tar -tf`. Refuse an absolute path, a part `..`, and more than one folder at the top. Refuse a link that
   leaves the folder, something below a link, and `..` after a name in the target of a link. Refuse a line of the
   listing with two link marks too, because nobody can say where the name ends. The real archives have none of these.
6. Unpack with `tar -xf --no-same-owner --no-same-permissions` and the limit of the job; then check that it is a version folder.
7. Delete the archive, rename the folder to its place, delete the temporary one.

A folder with this name that exists is never replaced: the version counts as installed. Leftover `.gamenode-*` folders older than
a day are deleted when the page opens; a younger one can belong to a second copy of the app.

**Why the `tar` of the system:** the app reads only `.7z` and ZIP. A reader for tar, gzip and xz with links and permissions is much code for
untrusted input. GNU tar has it, streams it, and is on every desktop with Steam. Without `tar` or `xz` the page says which program to install.
The process runs in its own group, so Cancel stops it.

### D4. Removing

Only a direct child of an `install` folder or of `<data>/proton` that is a version folder and no link. The worker checks this again at the
time of the removal; the path of the interface is not trusted. It is first renamed to `.gamenode-<random>`, then deleted, so a stop in the
middle leaves no half version. Versions in other folders are shown without the action, with the reason.

Removal is refused while a process runs from that folder, or while a DRM-free game that uses it runs or prepares. It is not refused because of use: the window names the DRM-free games whose
version or default it is, and the store games whose `execution_tool` had this name at the last scan. It says that the list of the store can be
incomplete, because Steam can also use a version for games that are not installed.

DRM-free games keep the choice of the removed version, so Play asks for another, as the first change decided. When it was the
default, the default stays set to the missing version as well, and the page shows this. Going back to Automatic silently would start old
prefixes with another Proton.

### D5. State

`Core` keeps the releases, the queue and the progress; `Snapshot` has a `ProtonView`. The size of a version is measured by a worker,
one at a time, when the page opens, and kept in memory by folder and time of change. Nothing is saved: the disk says what is installed.

### D6. The page

A loose list of every version hid the purpose of the page. It now answers three questions in order: which version the games use (the
default), what is on this computer, and where to get more. Each project has one row with what it is for and its newest version. The older
versions are in a window of the project. The folders that the user added are closed until they are needed.

## Risks / Trade-offs

- **Steam reads its tools only at its start** → the page says to restart it after an installation or a removal.
- **A removed version breaks a Steam game** → the window names the games it knows; Steam then uses its default or asks.
- **GitHub changes its answer or a project renames its files** → the release is not offered; nothing wrong is installed. Tests use saved answers.
- **ProtonUp-Qt installs at the same time** → different temporary names, and no existing folder is replaced.
- **A project is taken over** → the digest protects against a damaged download, not against a bad release. ProtonUp-Qt has the same limit.
