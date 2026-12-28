# Proposal

## Why

The achievements of newer Steam games, such as Path of Exile 2, show a trophy instead of their pictures. Steam's
web interface names a picture below `/steamcommunity/public/images/apps/`, but the pictures of these games are only
below `/community_assets/images/apps/` of another host. The old address answers 404.

## What Changes

- The Steam plugin gives the address of the new place when Steam names the old one.

## Impact

- `packages/plugin_steam`: `web.blood`.
- No change to the manifest, which already names the host, to the engine, the database or the protocol.
