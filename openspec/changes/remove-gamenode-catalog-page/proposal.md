# Proposal

## Why

The page Explore GameNode searches GameNode for games that are not on this computer. The website does this better, and the item takes a place in the sidebar that few people need.

## What Changes

- The page goes away, with its item in the sidebar, the button of a library search without results, the action of the command palette and its shortcuts.
- The code, texts, icons and commands that only this page used go away.
- The sidebar shows Browse only while there are discovered games.

## Out of scope

- The search of the match dialog, the suggestions for a game without a match, Add to GameNode, and the same offer after a session. They stay as they are.
- The lists of games that the stores give, which the code also names catalogs.

## Capabilities

### Removed Capabilities

- `desktop-gamenode-catalog`

### Modified Capabilities

- `desktop-shell`: the shortcuts and the command palette.
- `desktop-account-library`, `desktop-guest-mode`, `desktop-offline`: they no longer name the page.

## Impact

- Packages: `views`, `contract`, `library`, `engine`, `mock`, `demo`, `pluginlab`, `i18n` and `uikit`. The saved data does not change.
