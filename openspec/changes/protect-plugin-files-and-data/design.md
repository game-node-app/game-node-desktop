# Design

## Context

**Writing a file.** `write_whole` writes `<path>.new` and renames it (`packages/engine/services.blood:92-95`).
`files.write` uses it in the user's folder (`services.blood:278`) after a check of every step of `path`, but not of the
second name (`services.blood:252-258`). A file with that name gets the new content and then disappears with the rename.

The audit also expected that a link at `<path>.new` is followed. **It is not.** `std.sys.Fs.write` in Blood 0.0.22 writes
its own temporary file and renames it over the path, so a link is replaced and its target stays as it is. A small program
with a link at that name showed this on Linux. The second name in `write_whole` is therefore not needed at all.

**Kinds of data.** A plugin may use each kind that starts with its id and a dot, for reading, writing and in the list
(`services.blood:137,145`). `com.example.shelf.games` starts with `com.example.`, so the plugin `com.example` has it too.

**Reserved id.** `Manifest.read` refuses ids that start with `org.gamenode.` (`packages/plugin/manifest.blood:305`).
`org.gamenode` has two parts, so `valid_id` accepts it (`manifest.blood:235-238`).

**Finding games.** `library.discovery` is only a name in the table of permissions
(`packages/plugin/permissions.blood:24`). No code of the engine asks for it: `.Scan` needs only `store_start`
(`packages/engine/core.blood:325-331`), and `active` looks only at required permissions
(`packages/engine/pluginstate.blood:93-101`). When a plugin asks for it as an optional permission, the switch does
nothing.

## Decisions

### D1. `write_whole` calls `Fs.write` once

It makes the folder and calls `std.sys.Fs.write(path, bytes)`. That is already whole or nothing, and it chooses a name that
is free.

*Rejected:* `std.sys.Fs.write_atomic`, which other parts of the app use. It makes every file with mode `0644`.
`Fs.write` makes a new file with `0600` and keeps the mode of a file that is there. The private values and settings of a
plugin must not become readable for other users, and a file of the user must keep its mode.

*Rejected:* a check that `<path>.new` does not exist. It would refuse a good write, and another program can make the file
after the check.

### D2. Own kinds are one level below the id

A kind is the plugin's own when it is its id, a dot and one more part without a dot. `com.example` has
`com.example.shelf`, and `com.example.shelf` has `com.example.shelf.games`; no kind belongs to both. One function answers
for `data.publish`, `data.remove`, `data.get` and `data.list`.

*Rejected:* a look at the ids of the installed plugins. The worker does not have that list, and the answer would change
when the user installs another plugin.

A plugin that wants a deeper kind names it in `scope.kinds`, and the user sees it in the review.

### D3. `org.gamenode` is compared too

The check becomes: the id is `org.gamenode` or starts with `org.gamenode.`. The id of a bundle has no rule today
(`packages/plugin_pack/pack.blood:176`), and the review shows the name of the bundle, so the same function checks it.

### D4. Without `library.discovery`, a store is off

`refresh_plugins` counts a provider as working when it is active **and** has `library.discovery`. An official plugin has
what its manifest names. This uses the way that exists for a stopped store: it leaves the list of stores, a scan that runs is
forgotten, and saved games stay in the database. When the permission comes back, the app scans, as after a start.

*Rejected:* a check in `.Scan` that answers with an error. The stores page would show a failure for something that the
user chose.

*Rejected:* making the permission required for every provider. A manifest that is accepted today would be refused, and the
installed plugin would stop.

A provider of the user that does not name the permission at all is not scanned. All providers in this repository name it.

## Risks

- A plugin that uses deeper kinds of its own gets `permission_denied` after the update of the app. The plugins and the
  examples in this repository use none. The release notes must say it.
- Shared data in deeper kinds stays on the disk until the plugin is removed with its data. Nobody can read it without a
  scope.
- A store without the permission disappears from the filters, as a stopped store does. Its page still shows the switch.
