# Design

## Context

The snapshot already says which system this is: `snap.info.windows`. Settings (`views/settings_library.blood:221`, `:307`) and save protection (`views/detail.blood:15`) use it. These places do not:

| Place | Offer |
| --- | --- |
| `views/shell.blood:105` | "Add a game" in the app menu |
| `views/shell.blood:195-196` | "Add a game" and "Search another folder" in the sidebar |
| `views/shell_dialogs.blood:40` | "Add DRM-free game…" in the palette, and the settings items of these pages |
| `views/home.blood:138` | the folder of the first page |
| `views/library.blood:720` | third step of the first-run guide, and its introduction |
| `views/game_menus.blood:52`, `:103` | "Game tools…" |
| `views/detail.blood:384`, `:434` | "Game tools" in the details |

In the engine:

- `engine/local.blood:198`: `PickGame` is refused with a message.
- `engine/local.blood:185` and `:391`: `AddWatch` is not refused. It opens the dialog and saves the folder. `discover` (`:380`) returns at once on Linux, so nobody checks it.
- `engine/tools.blood:58`, `:75`, `:120`: no check of the system. `tool_tick` (`:35`) also asks for new releases of tools on Linux.
- `engine/pluginstate.blood:693`: the same action is refused for a plugin.

`views/settings.blood:16-20` has fixed lists of rows for the search. On Linux the page does not draw the rows of DRM-free games, the first four of Backups, and the three about the start with Windows and the tray. The last three are also not drawn on Windows when there is no tray.

## Goals / Non-Goals

**Goals:** Linux offers only what works there; a tool that is already installed does not become a trap.

**Non-Goals:** new features on Linux; a general system of capabilities.

## Decisions

### D1. Hide, not disable

`DESIGN.md` says that an action that is not available stays visible and disabled, with a reason. That helps when the user can do something about the reason. Here nothing on this computer changes it. The Settings pages stay in the list and explain that the feature exists on Windows, so the information is not lost.

*Alternative considered:* disabled items with "Windows only". A new user would see up to seven of them and could use none.

### D2. Use `info.windows`

*Alternative considered:* one flag for each feature in the snapshot. It would be cleaner if one of the features came to Linux alone. Then it is a small change; now all flags would have the same value.

### D3. The engine refuses too

`AddWatch` and the answer of its dialog answer with the present message "not available on this system". No dialog opens and nothing is saved. The tool commands that open the window for a game without a tool, install, update, choose a target or fetch releases do nothing: `ToolErrorCode` has no code for this, the contract stays as it is, and the window does not offer these commands on Linux. `tool_tick` does nothing on Linux.

*Alternative considered:* change only the interface. The rule would then depend on every present and future button.

### D4. An installed tool can be removed

Earlier versions could install a tool on Linux. If the app has a record of a tool in a game, "Game tools" stays in the menu and details of this game, and the window offers only Remove. The engine allows Remove and its checks on every system. When the last tool is gone, the item is gone too.

The download cache follows the same idea: the card stays on the page while it is not empty, so its space can be freed.

*Alternative considered:* hide everything. Windows files would stay in the game folder without a way to take them out.

### D5. Rows of the search come with their condition

`topics(a)` gets the app and leaves out the rows whose condition is false. The page and the search use the same small functions for the conditions (`has_local`, `has_background`, `has_tools`). A topic stays in the list; it can still be found by its title and description.

*Alternative considered:* collect the rows while the page is drawn. Only one page is drawn at a time.

### D6. The first-run guide

On Linux it has two steps, and the introduction does not speak of a folder. The numbers of the steps come from the list.

## Risks / Trade-offs

- **Someone on Linux may use tools with Proton games today.** The feature was never supported there, and removal stays possible.
- **The parallel work on the present specifications** touches the same requirements. The four modified ones below must be compared again before this change is archived.
