# Proposal

## Why

Three defects make a DRM-free game lose what the user gave it.

- **Play time counts twice at GameNode.** A DRM-free game can take over the tracking of a store game. After the
  user locates its program again, the app forgets that. It then sends the time that it measured, and GameNode
  adds it to the total of the store for the same play.
- **A game added without a network stays without its catalog game** until the app starts again. A found game
  shows "no match" although nobody could be asked.
- **The game editor closes on Save before the engine answers.** When the engine refuses the change, everything
  the user typed is gone. When another change is running, the user is not even told.

## What Changes

- A game that is located again, comes back after a removal, or gets another of its programs keeps the store entry
  that it took over.
- At the end of every scan, a DRM-free game without this link whose program lies in the folder of an installed
  store game gets the link back. GameNode then takes back the measured time that was sent for it.
- A catalog question that fails is asked again after five minutes, and as soon as the session is verified. A
  failure is never kept as "no match".
- The editor stays open until the engine answers. It closes when the change is saved. Otherwise it keeps the
  typed text and says why. A Save that arrives while another change runs gets an answer too.

## Out of scope

- A registration that lost its link and whose program is now **outside** the folder of the store game. Nothing in
  the database tells it from a separate copy; see the design.
- Commands other than Save that the engine drops while another change runs (remove, answer to a conflict).
- Asking again for the matches of store games: they have their own plan (`plan_lookups`).

## Capabilities

### Modified Capabilities

- `desktop-drm-free-games`: four added requirements. No present requirement changes.

## Impact

- `packages/engine`: `local.blood`, `localwork.blood`, and their tests in `local_tests.blood` and
  `measured_tests.blood`. The test lab of `engine_tests.blood` gets a switch for "no network".
- `packages/contract`: `local.blood` gets the answer to an edit and one more `LocalProblem`.
- `packages/views`: `local_dialogs.blood`, `app.blood`, `notices.blood`, and tests in `screen_tests.blood` and
  `values_tests.blood`.
- `packages/i18n/texts.json`: one text, in English and Portuguese.
- No change of the database: `local_games.took_over_entry_key` exists. No change of the plugin protocol.
