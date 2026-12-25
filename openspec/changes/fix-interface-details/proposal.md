# Proposal

## Why

These are small errors in the interface. Each one makes the user stop and ask what happened:

- Enter or a double click on a game that cannot start does nothing, although the specification asks for the details with the reason.
- The menu key without a selection opens a menu that is not drawn. After that the keyboard shortcuts do not work.
- The diary offers Play for a game that is not installed.
- "Not a game" works offline, but it cannot be taken back offline.
- Some texts are wrong: "try again in 2 min" is invented, a match by the id of the store is described as "by title and year", "this game" is English in the Portuguese interface, old times are "49 h ago", and the sync window speaks of the tray when the app does not use it.
- "Family shared" is offered as a filter when no store has shared games.
- Saved views can be renamed or deleted only with the right mouse button.

## What Changes

- A game that cannot start opens its details, with the reason.
- The menu key selects the focused game first. If there is nothing to show, no menu opens.
- The diary shows Play only as available when it is, and gives the reason when not.
- "Not a game" follows the other match actions: disabled with a reason when there is no verified session.
- The texts say what is true. Times over one day are given in days.
- "Family shared" is offered only when it can have a result.
- Each saved view has a menu button that also works from the keyboard.

## Out of scope

- An Install button in the diary.
- Changes in the automatic match itself, or when the stores are asked again.
- Saved views in a new place, or a new order for them.

## Impact

- `packages/views`, `packages/contract` (`library`, `diary`), `packages/library`, `packages/engine` (`diary`), `packages/mock`, `packages/i18n/texts.json`.
- No database change: the origin of an automatic match is known from the present data.
