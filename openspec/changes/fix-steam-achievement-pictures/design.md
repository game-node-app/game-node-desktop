# Design

## Context

On 2026-12-28 the first picture of each of 399 games of one library was asked from both places. The new place had all of
them. The old one had no picture for 6 of them, and did not answer in time for one more.

## Decisions

### D1: The plugin changes the address

Where Steam keeps its pictures is knowledge of the store, so it belongs in the plugin. The engine and the store
keep addresses as they come. An address of another shape stays as it is.

### D2: No second try at the old place

The new place had every picture that the old one had, so one address is enough.

### D3: No migration

Lists that were saved before keep the old addresses until their next read. Selecting a game reads its list again when
it is older than an hour, and the background read does so after a week. A migration would put an address of a store in
the database package.

## Risks

- Pictures that were saved under an old address are downloaded once more. The old files stay until the user clears
  the pictures.
