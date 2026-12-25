# Design

## Context

**Heroic.** The manifest names the folders of the package first and the one of the Flatpak last
(`packages/plugin_heroic/plugin.json`, `provider.roots.linux`). `scan` reads them one after the other with one `Found`
(`packages/plugin_heroic/scan.blood:155-170`), and `add` drops each id that was seen (`scan.blood:116-118`). Inside one
folder the installed games come first, but the library of the first folder comes before the installed games of the second.
So:

- a game that is only in the library cache of the old folder is kept as *not installed*, and its installed copy in the
  Flatpak is dropped;
- a game in the old `installed.json`, whose folder was deleted, is kept with that dead folder.

**Packages.** `read_entry` takes each visible entry of the category Game
(`packages/plugin_packages/scan.blood:86`). The entry of Steam on Arch has
`Categories=Network;FileTransfer;Game;`. `scan` gives it the program that it becomes (`scan.blood:259-268`), and the engine
takes a process of exactly this program as the game. When the launcher is a real program and not a script, its open window is
a session. The store has no counter, so measured time may go to GameNode (`packages/engine/measured.blood:52-56`).

**`exclude_ids`.** The field exists (`packages/plugin/manifest.blood:172`), but only `merge_catalog` reads it
(`packages/library/machine.blood:589-593`). `scanned` and `merge_scan` do not (`machine.blood:504-565`). The Steam plugin
leaves its tools out by itself in its scan. A new entry in the manifest of the package plugin would therefore change
nothing without D2.

## Decisions

### D1. Heroic: one list for each folder, then the best record

Each folder is read into its own `Found`. Then, for each id, the record with the highest rank stays; with the same rank,
the first folder stays, as today:

1. installed, and its folder exists or the record has none (a web page or a game of another launcher);
2. installed, but its folder does not exist;
3. only in a library.

The record is taken whole. A mix of two records could have the folder of one copy and the runner of another.

*Rejected:* the Flatpak first. It would hide games of the package in the same way for users who moved the other way.

*Rejected:* leaving out installed games without a folder. A disk can be away for a while, and the present behaviour keeps
the game.

### D2. The library leaves out excluded ids of a scan

`scanned` takes out records whose id is in the `exclude_ids` of the provider, before it counts and merges them. An entry
that is there from an earlier scan becomes *not installed*, as for every game that a scan does not find any more, and leaves
the lists. Its sessions stay.

*Rejected:* a list of names inside `plugin_packages/scan.blood`. The manifest already has a field that says this, plugins of
others get the same rule, and a fix in one place serves all.

### D3. The packages of three launchers

`exclude_ids` of the package plugin gets the package names of Steam, Heroic and Lutris on Arch, Debian, Ubuntu, Fedora and
openSUSE. The start of the list is `steam`, `steam-launcher`, `steam-installer`, `heroic`, `heroic-games-launcher`,
`heroic-games-launcher-bin` and `lutris`. Task 2.1 checked the names in the package lists of the distributions and of the projects, not on each system: `steam` on Arch, Fedora (RPM Fusion) and openSUSE; `steam-installer` on Debian and Ubuntu, and `steam-launcher` from the package of Valve; `heroic` from the `.deb` and `.rpm` of the project; `heroic-games-launcher-bin` and `heroic-games-launcher` on the AUR; `lutris` everywhere. The list stays as it is. dpkg answers with `name:arch`, and the plugin already keeps only the name.

*Rejected:* leaving out each entry that opens an address (`MimeType=x-scheme-handler/…`). A real game can have one too.

*Rejected:* reading the category Game in another way. Launchers and games have the same category, and nothing else in the
entry tells them apart.

## Risks

- A package name that is not in the list shows its launcher again. The user can hide it, and the list is one line.
- Time that a launcher already has at GameNode is not taken back. To delete play time by itself is worse than an old wrong
  number, which the user can correct by hiding or excluding the entry.
- The new check of folders asks the disk once for each installed game that is in more than one folder, not for all games.
