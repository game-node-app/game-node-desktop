# Proposal

## Why

On Linux the user configures the performance overlay of each game in GameNode (`configure-mangohud`). On Windows there is nothing. RivaTuner Statistics
Server (RTSS) is the usual overlay there, but its settings are in several windows, and it has one active layout for all games.

A prototype on 2026-12-31 showed that GameNode can give RTSS a layout, that RTSS reads the sensors itself, and that a running game gets a new layout without
administrator rights. The facts and their limits are in [research.md](research.md).

## What Changes

- On Windows the user configures **RTSS** inside GameNode with the profiles of MangoHud: what it shows, position, layout, size, background, start hidden and shortcuts.
- One default profile is in **Settings > Overlay**. Each game is *Off*, uses the *Default profile*, or has a *Custom* profile. Changes show at once in a running game.
- The user installs RTSS. GameNode finds it and says what is missing: not installed, too old, not set up, or not running.
- **GameNode does the setup of RTSS**, once, after a click and one administrator request. It turns on two plugins of RTSS, sets the layout of GameNode, and binds
  `Ctrl+Shift+F12` as the key that loads the layout again. It keeps the former values, and *Remove from RTSS* puts them back.
- **FPS limit** in the default profile and in the profile of a game. The default one is the global limit of RTSS, so it also limits games that are *Off* and other 3D programs; the
  application says so. RTSS keeps the limits in a protected folder, so each change of a limit has an *Apply* button and an administrator request.
- GameNode loads the layout of a game when it starts and an empty one when it ends. RTSS finds the game itself, so there is no activation in a store.
- The same screens in Big Picture.

Out of scope: installing, updating or bundling RTSS; a layout editor; the user's own `.ovl` file; more RTSS options as text; a
shortcut that switches the FPS limit; Wine/Proton and battery as metrics; two different overlays at the same time; other sensor programs; logs; a change to MangoHud on Linux.

## Capabilities

### New Capabilities

- `desktop-windows-game-overlay`: the performance overlay of games on Windows: the setup of RTSS, profiles, the mode of each game, the FPS limit and the removal.

### Modified Capabilities

- `desktop-settings`: the topic Overlay for RTSS on Windows. The Proton topic is now Compatibility, and the MangoHud topic is now Overlay.
- `desktop-big-picture`: the RTSS screens.
- `desktop-local-state`: the former values of RTSS and the applied limits.

## Impact

- **Packages**: `contract`, `store` (one migration), `engine`, `os` (shim for Windows), `gamenode` (an elevated start), `views`, `mock`, `demo`, `i18n`. No plugin of a store changes.
- **Files of RTSS**: `Profiles\Config`, `Plugins\Client\OverlayEditor.cfg`, `Plugins\Client\HotkeyHandler.cfg`, and one profile for each limited program and for GameNode.
- **Guides**: a new `docs/rtss.md`; `docs/development.md`, `docs/windows-verification.md` and `DESIGN.md`.
- **Unarchived changes**: this change uses the profiles, screens and tables of `configure-mangohud`. Its capability `desktop-game-overlay` is not in `openspec/specs/` yet, so
  Windows gets a capability of its own. Archive `configure-mangohud` and `add-emulated-games` first: all three modify "Navegação por tópicos", and the text here holds the topics of all.
- **Dependencies**: none new. RTSS 7.3.7 or later stays an optional program of the user.
