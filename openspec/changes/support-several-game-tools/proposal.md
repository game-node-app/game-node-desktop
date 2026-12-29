# Proposal

## Why

The engine keeps a list of game tools, but the window can only reach the first one, and nothing stops two tools from replacing each other's files. People ask for
MFG Unlocker, which gives DLSS Multi Frame Generation to RTX 20, 30 and 40 cards. It is one library beside the game, so it fits the present way of installing once several tools work.

## What Changes

- Game tools shows every supported tool with its state in the game, and lets the user choose one.
- Each tool has its own DLL names, default name, channels, package names and rules. A tool without Nightly releases shows no channel.
- An installation never replaces a file that another tool put there. The window says which tool has the name.
- **MFG Unlocker** is added in its standalone form, on Windows and on Linux with Proton, marked as experimental.
- Every tool has the same anti-cheat warning and confirmation that OptiScaler has today.
- Tools can be together in a game. Only a file that both need stops an installation.
- MFG Unlocker is refused for 32-bit programs, which it cannot run in.
- On Linux, the start of a DRM-free game and the launch options to copy have what every tool of the game needs, also variables such as `PROTON_NVIDIA_NVCUDA=1`.
- The list of titles with anti-cheat gets the games that the guide of the mod names.
- When the library of a tool is gone or changed right after an installation, the folder goes back as it was and the window says that security software may be the cause.

## Out of scope

- MFG Unlocker as a plugin of OptiScaler, and the OptiScaler build of its author.
- Games without DLSS Frame Generation: the folder `Only for games without DLSS`, and the files of Intel for XeMFG.
- The Bink names, which need a file of the game to be renamed.
- A list of the best DLL name for each game, and detection of the graphics card.
- Changes of the settings inside a tool, and ReShade or other tools.
- Writing the launch options of a store.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-game-tools`: several tools in one game, names and limits for each tool, MFG Unlocker, and variables on Linux.
- `desktop-settings`: the Tools panel lists more than one tool and says which are experimental.

## Impact

- `packages/contract` (tools), `packages/engine` (tool rules, tool work, tools, start with Proton), `packages/proton` (variables of a start), `packages/views`, `packages/i18n`, `packages/mock`.
- No change of the database: the releases are already kept for each tool, and the record of an installation keeps its form.
- No change of the plugin messages or manifests.
- Network: one more repository on GitHub, `dashdogy/MFG-Unlocker`, asked by the present check for updates.
- License: the app downloads the package from the author and does not redistribute it. The library is MIT, with program data of Intel under the terms of the XeSS SDK.
- Guides: `docs/proton.md`, `docs/development.md`, `docs/privacy.md`, `README.md`, `README.pt-BR.md`, and the two verification records.
