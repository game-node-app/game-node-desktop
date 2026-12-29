# Proposal

## Why

The website lets a user choose the cover of a game from those of IGDB. In the desktop app the cover and the artwork of
a game are fixed, and only a DRM-free game can have an own cover. A user who does not like a picture has no way to
change it.

## What Changes

- A new window, "Game pictures", with two parts: Cover and Artwork. It opens from the detail pane, from the menus of a
  game and from Game settings of a DRM-free game.
- Each part offers the default picture, the pictures that IGDB has for the game, and a picture from the computer.
- A choice applies at once and to every copy of the game in the library. "Default" takes it back.
- The chosen artwork shows in the detail pane, on Home and in the picture of a session.
- The own cover of a DRM-free game moves to the new window. It no longer waits for Save in Game settings. Own covers
  that exist today stay.
- Everything stays on this computer. The app neither reads nor changes the cover that the user chose on the website.

## Out of scope

- Any exchange of choices with GameNode, in either direction, and a change of the server or of the website.
- Screenshots as artwork, a picture from a web address, and an editor to cut or move a picture.
- A change of many games at once.
- A new rule for the default artwork, or larger default pictures.
- Pictures that a plugin sets, apart from the cover of a DRM-free game, which works as today.

## Capabilities

### New Capabilities

- `desktop-game-pictures`: choose the cover and the artwork of a game on this computer.

### Modified Capabilities

- `desktop-drm-free-games`: the own cover is chosen in the new window and applies at once.

## Impact

- `packages/contract`: the view and the commands of the window; `has_artwork` becomes the name of a file;
  `Registration.custom_cover`, `picked_cover` and `cover_error` go away.
- `packages/store`: a migration with two tables; the own covers of today move there.
- `packages/account`: reads the cover options and the artworks of a game. Both addresses are public and exist.
- `packages/library`, `packages/engine`: which picture a game shows, downloads, own files, cleaning.
- `packages/views`, `packages/i18n`, `packages/mock`, `packages/demo`: the window, its texts and its pictures.
- `docs/privacy.md`, `docs/offline.md`, `DESIGN.md`, `.changeset`.
- No change of a plugin, of the protocol of plugins or of the server.
