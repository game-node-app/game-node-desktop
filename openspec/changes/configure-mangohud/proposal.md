# Proposal

## Why

GameNode can turn MangoHud on only for a DRM-free Windows game, with one switch and no settings. For a game of a store, the user must write a launch
option in the store, and must edit a text file or use another program to choose what MangoHud shows. Issue
[#16](https://github.com/game-node-app/game-node-desktop/issues/16) asks for MangoHud in more games.

## What Changes

- The user configures MangoHud inside GameNode on Linux: what it shows, position, layout, size, background, FPS limit, toggle key and more options as text.
- One default profile is in **Settings > Overlay**. Each game is *Off*, uses the *Default profile*, or has a *Custom* profile.
- A new **MangoHud** window per game opens from the game menus, the detail pane and Game settings. Changes apply at once, also while the game runs.
- In **Big Picture**, a controller-friendly MangoHud screen edits the default profile in Settings and the profile of a game from its Game Options,
  with a live 16:9 preview, the same modes and store actions, and an overlay details card on ultrawide.
- It works for DRM-free games, native and Windows ones, for emulated games with an emulator that is not a Flatpak, and for Steam, Heroic and Lutris.
- The user activates MangoHud once for each store game, with the store closed when it needs that. GameNode then edits **the launch options of Steam**, or the
  MangoHud and environment settings of that game in Heroic or Lutris. It does so only after a click, keeps the text of the user, and can remove its part.
- The default profile can instead follow the `MangoHud.conf` of the user. GameNode never writes to that file.
- Two new plugin questions, `launch.get` and `launch.set`, put variables and a wrapper into the start of a store game. They name no program, so that later
  changes can use them for other variables.
- The MangoHud switch in Game settings becomes a row that opens the window. Games with the switch on keep MangoHud on.

Out of scope: Steam, Heroic, Lutris and emulators in a Flatpak; games of the Epic Games Store that its own launcher starts; GOG, Xbox and the package manager
plugin; Windows; installing MangoHud; gamescope and `mangoapp`; GameMode for other games; a screen for free variables of store games; upload of
MangoHud logs; recording a key by pressing it; plugins that start a game themselves.

## Capabilities

### New Capabilities

- `desktop-game-overlay`: the performance overlay of games on Linux: profiles, the mode of each game, the window, how a start gets the overlay and what
  happens in the store.

### Modified Capabilities

- `desktop-plugin-api`: a store may answer `launch.get` and `launch.set`.
- `desktop-providers`: Steam, Heroic and Lutris change the start of one game on request.
- `desktop-settings`: the topic Overlay (MangoHud), and the topics Compatibility (Proton) and Emuladores that the program already has.
- `desktop-settings`: the topic Overlay (MangoHud), and the topics Compatibility (Proton) and Emuladores that the program already has.
- `desktop-big-picture`: the MangoHud screens in Big Picture, opened from Settings and from Game Options.
- `desktop-local-state`: profiles and modes are kept on this computer.

## Impact

- **Packages**: `contract`, `store` (migration 24), `engine`, `plugin`, `plugin_host`, `plugin_sdk`, `plugin_steam`, `plugin_heroic`, `plugin_lutris`,
  `views`, `mock`, `demo`, `i18n`.
- **Files of other programs**: `localconfig.vdf` of Steam, `GamesConfig/<app>.json` of Heroic, `games/<config>.yml` of Lutris, each with a copy before the change.
- **Guides**: `docs/proton.md` says that GameNode does not change the launch options of Steam, which stops being true. Also `docs/plugins.md`,
  `docs/emulators.md`, `docs/linux-verification.md` and `DESIGN.md`.
- **Unarchived changes**: the requirement "Options of a Windows game", which names the MangoHud switch, is only in `run-windows-games-with-proton`. This change
  corrects it there, because a delta cannot modify a requirement that is not in `openspec/specs/`. `add-emulated-games` also modifies "Navegação por
  tópicos"; the later one to be archived must keep the topics of both.
- **Dependencies**: none new. MangoHud stays an optional program of the system.
