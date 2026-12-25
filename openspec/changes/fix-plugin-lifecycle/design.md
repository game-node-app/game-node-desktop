# Design

## Context

**Update that fails.** `.Update` marks the plugin as busy and starts the download
(`packages/engine/pluginstate.blood:266-272`). When the file does not arrive or has another sum, the worker answers
`.Refused { code: "download", part: "" }` without the plugin (`packages/engine/pluginwork.blood:234`). A file that
arrives but is no good package gives the same answer from `offer_file` (`pluginwork.blood:71-74`), which knows the id and
uses it only for `.Offered`. `.Refused` frees only the plugins of the open offer (`pluginstate.blood:412-417`), and an
update has none yet. The id stays in `px.busy`, and `.Update` returns early for it (`pluginstate.blood:268`).

The same lines have a second fault: a refused update of A frees the plugins of an offer B that is open or being
installed.

**Stopped extension.** The third end within ten minutes puts the plugin in `px.problems` (`pluginstate.blood:436-448`),
and `refresh_plugins` does not start it again (`pluginstate.blood:144`). `active` does not look at `px.problems`
(`pluginstate.blood:93-101`), so `tell_extensions` goes on, and `tell_extension` finds no run and starts the program for
one event (`pluginstate.blood:156-166`). `tell_settings` takes the same way (`pluginstate.blood:476-479`).

**Versions.** `compare` puts the pre-release parts in the order of their text
(`packages/plugin/manifest.blood:272-274`). It is used for the update list (`packages/plugin_pack/feed.blood:63-66`), for
the refusal of an older package (`pluginstate.blood:211`), and for updates of the app
(`packages/engine/updatework.blood:132,179`).

## Decisions

### D1. `.Refused` has the plugin of the update

The event becomes `Refused { code, part, update: str }`, with the same meaning as in `.Offered`: `""` is an import. The
core frees that id. The loop over the open offer goes away: a failed installation has its own event, `.InstallFailed`,
which does that work. `px.view.reading` ends only for an import, because only an import sets it.

*Rejected:* a new event for downloads. `offer_file` can refuse an update too, so there would be two ways to forget the
id.

The known release stays in `px.updates`, so the user can press the button again.

### D2. The guard is in `tell_extension`

`tell_extension` returns when `px.problems` has the plugin. Both callers go through it.

*Rejected:* the check in `active`. `active` also decides about permissions, the settings form and the status, and the user
must still be able to open the form of a stopped plugin.

This also stops an extension that is not resident after `changed_files` or `start`. The specification asks for it: a
plugin that cannot start at all is stopped at once. The problem goes away when the user stops and starts the plugin,
changes a permission, installs or goes back, or when the account changes; that does not change.

### D3. Semantic Versioning for the pre-release part

The parts between the dots are compared one by one: two numbers by value, a number before a text, two texts by their
bytes, and the shorter list first when all the others are equal. Numbers of any length are compared without a
conversion: without leading zeros, first by length, then by text. The build part after `+` does not count, as today.

*Rejected:* refusing pre-release versions. Publishers use them, and `valid_version` accepts them.

## Risks

- A plugin with `beta10` and `beta9` (without a dot) keeps the order of text. That is the rule of Semantic Versioning, and
  `docs/plugins.md` will say it.
- An event that comes while an extension is stopped is lost. It is not kept for later: the extension can ask for the
  present state when it starts.

## Found and left out

`.Offered` of an update replaces a review that the user opened in the meantime (`pluginstate.blood:406-411`), because
`.Update` looks for an open review only at its start. It needs a decision about what the user sees and is not one of these
defects.
