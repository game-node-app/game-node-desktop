# Steam playtime counter

The Steam plugin (`packages/plugin_steam/counter.blood`) answers `counters` from
`userdata/<accountid>/config/localconfig.vdf`. It reads the file directly, under the
Steam roots that the app gives it at the start, the same ones as for `scan`.
The account folder identifies a local Steam account; it is independent of the
signed-in GameNode account, which owns the imported totals in GameNode's database.

The KeyValues path is
`UserLocalConfigStore/Software/Valve/Steam/apps/<appid>` (case-insensitive keys).
`Playtime` is a nonnegative integer in minutes, converted to seconds with checked
multiplication by 60. `LastPlayed` is a nonnegative Unix timestamp in seconds.
Per app, select the account with the latest valid `LastPlayed`; never sum local
accounts.

While a Steam account is connected, the plugin also asks Steam for that account
([steam-web-session.md](steam-web-session.md), "Play times"). It is the only source of the first played
date. The connected account wins over the other local accounts. For a game in both places, the higher total and
the later date count, because Steam and the file get an update at different times. When Steam does not answer,
the file is enough. With an expired token the plugin answers `expired`; the app opens the session again and, when
it cannot, asks once more without a session. Account folders and roots are processed in sorted order so ties are stable.

A missing file, malformed account, absent app, absent required field, negative
value or overflow produces no new total for that app. Existing totals stay
unchanged. Other account files remain readable. Diagnostics contain no file
contents, credentials or command lines.

Steam writes can be delayed. Read at startup, after every scan, immediately on
exit of a game, and at +1 minute and +5 minutes after exit. A missing or unchanged
read does not reset a stored total; later scheduled reads can observe the update.

Synthetic fixtures verify 754 minutes → 45240 seconds, case-insensitive paths,
latest-account selection, isolated malformed accounts, missing entries, overflow
and a file updated between reads. They need no account login.

Store is the default global source. Internal uses local measured sessions
instead. The app records those sessions with each source, for the session recap;
with Store they do not change the total. Games without a supported counter always use Internal. Changing source
keeps both histories separate; imported Steam totals are never added to sessions.
