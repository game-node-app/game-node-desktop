# Proposal

## Why

In some places the interface tells something that is not true, or says nothing:

- "Open folder" in the window that removes a DRM-free game and in the window for save copies does nothing.
- "Settings saved", "Tool cache cleared" and the message after a store sign-out appear before the work is done. When it fails, the user sees a success, and sometimes an error directly after it.
- The status bar does not show the running game when a search, a filter or a closed group hides its row.
- The command palette says "Open" instead of "Install" for the same reason, and the window with achievements has no title.
- While captures of one game are sent, the window of another game still offers Send. The request is lost without a message.

## What Changes

- Both folder buttons open their folder.
- A message of success comes only after the result. A switch that applies at once has no message; its new state is the answer.
- The running game, the action in the palette and the title of the achievements come from the engine and do not depend on the visible rows.
- Send is disabled, with the reason, while other captures are sent. If the engine refuses a request to send captures, the user gets a message.

## Out of scope

- A queue for captures of several games.
- The message "Copied", which is already taken back when the copy fails.
- New messages for actions that show their result by themselves.
- Game names in problem reports: this was examined and is not a defect (see the design).

## Impact

- `packages/contract` (`command`, `library`, `snapshot`, `diary`), `packages/engine` (`core`, `saves`, `accounts`, `tools`, `toolwork`, `share`, `achievements`), `packages/library`, `packages/views`, `packages/mock`, `packages/i18n/texts.json`.
- No database change and no change for plugins.
