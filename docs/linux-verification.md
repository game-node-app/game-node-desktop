# Local Linux foundation verification — 2026-11-04

Build host: Ubuntu 26.04 under WSLg, x86-64. Rust 1.99.1, Slint 1.18.1.
The user installed `libxkbcommon-x11-0`, `xdg-utils`, and
`x11-xserver-utils` before these checks. X11 reports one connected 3440×1440
display.

Verified:

- The production Linux binary started with its default Skia renderer, created
  its isolated application database, and remained alive without startup errors
  until the five-second smoke-check timeout.
- The Winit software-rendered UI review harness launched and rendered the
  signed-out, empty-library, and Settings/About screens on X11. The snapshots
  were visually reviewed. Settings displayed the active software renderer.
- The Linux release tar archive rebuilt successfully with its binary, icon,
  notices, README, and install/uninstall scripts.
- With a temporary home directory, the shipped installer registered through
  `xdg-mime`; reinstall stayed at the same path with spaces. The generic XDG
  `xdg-open` path launched the registered executable and passed an
  `app.gamenode://` URI containing encoded spaces and shell syntax unchanged.
  Uninstall restored an earlier handler, removed a registration when there
  was no earlier handler, and preserved user data.
- Core geometry and Linux X11 display-parser tests pass; `xrandr` reports the
  active display. The app's production startup also succeeded on this X11
  session.

Limits:

- WSL's `xdg-open` detects WSL and routes schemes to Windows through
  `rundll32.exe`. To exercise Linux desktop-entry dispatch, the isolated test
  selected `DE=generic`. The dispatch test substituted a capture wrapper at
  the installed executable path; Linux IPC tests separately cover intact URI
  forwarding.
- Slint's Winit integration explicitly selects X11 under WSL because the WSL
  Wayland compositor may restart. Unsetting `DISPLAY` therefore did not provide
  a Wayland session. A non-WSL Wayland walkthrough remains unverified.
- This host did not have a real Secret Service session. Linux credential
  fallback, permissions, and keyring behavior are covered by adapter tests, but
  actual sign-in/session restoration and both live storage states remain open.
- Window geometry planning and persistence are implemented and unit-tested;
  live move/resize/maximize/restart interaction remains open.

## Step 3: playtime and background acceptance

Needs a native Linux machine; the native desktop acceptance run is left to the
Linux milestone. WSL cannot establish these native Linux acceptance results.
No item below is marked as executed by this change's automated checks.

- [ ] Build and launch as in step 2; scan, matching, covers, Play and Add remain
  usable, with the existing renderer and credential behavior.
- [ ] Closing the window quits and releases the single-instance endpoint.
- [ ] Tracking reports unavailable. No measured sessions are recorded, no running
  indicator appears in grid/list/detail, and Play has no Running restriction.
- [ ] No tray backend or tray icon is enabled for Linux.
- [ ] No autostart entry is registered or changed (including XDG autostart and
  systemd user units).
- [ ] Sync preferences persist across restarts and remain keyboard accessible.

The process adapter's Linux unit tests cover `/proc` listing, real parent identity,
reused-PID refusal and confirmed exit watching. Native playtime, window-close and
integration acceptance above still require a native Linux run.

## Issue #2: experimental tar launcher

Implementation checks used throwaway directories under `/tmp/opencode`, isolated
HOME/XDG paths and a capture executable instead of the graphical application.
No host desktop association was changed and no container or VM infrastructure
was introduced.

Verified:

- Bash syntax and whitespace checks.
- Release build and tar packaging via `scripts/package-linux.sh`; archive
  inspection confirmed the current scripts, launcher execute permissions,
  binary, artwork and license notices.
- Launcher argument forwarding, repeat launch without rewriting the desktop
  entry, conflicting installations, relocation, registration failure, portable
  cleanup, stable-path installation and cleanup with unrelated files retained.
- Real generic `xdg-mime` registration/query/cleanup and `desktop-file-validate`.
- Real `gio launch` desktop-entry dispatch with spaces, quotes and a dollar sign
  in the executable path, preserving the complete synthetic callback URI.

GIO could not resolve an executable path containing a percent sign despite a
valid desktop entry. The launcher and installer therefore reject such paths
with an explicit message rather than claim successful integration.

These are script/integration smoke checks, not Arch/KDE or real-provider login
acceptance. The full package walkthrough in
[the implementation plan](linux-tar-launcher-plan.md) remains pending; the user
startup result below covers only part of it.
Unlike the earlier installer, this launcher refuses foreign protocol associations
by default. Explicit `--force` consent permits replacement, with restoration on
uninstall only if the previous desktop entry still exists and the user has not
chosen another default since.

Follow-up smoke checks covered force-option consumption, help and `--`, actionable
conflict guidance, remembered handlers, restoration, later user choices and
continued file-ownership protection. Real `xdg-mime` and Qt 6 were also exercised
with an isolated KDE environment and a substituted KDE cache command, including
GIO callback dispatch through a package path with spaces. This is not a live
KDE-session acceptance run. The registration subprocess locates Qt's unversioned
`qtpaths` under `/usr/lib/qt6/bin` when absent from PATH. The desktop entry uses
`/usr/bin/env` as its fixed executable so older xdg-mime parsers can resolve
launchers whose paths contain spaces.

Error-dialog selection was checked with substituted `kdialog` and `zenity`
commands: KDE-tool preference, Zenity fallback, missing tools, and headless
execution all preserve stderr and a failing exit status. No real host dialogs
were opened; visibility after a file-manager launch remains a manual check.

### User-reported graphical startup

The user reported successfully opening the release package's launcher by
double-clicking the script in the file manager. The application restored the
existing session after a few seconds; the supplied screenshot shows the signed-in
library. Reference environment: Arch Linux, KDE Plasma 6.8.2, Wayland, Firefox
159.0 and kernel `7.2.14-zen1-1-zen`. The exact package commit was not recorded.

This confirms launcher startup and existing-session restoration, not a fresh
Firefox sign-in, browser protocol prompt, or graphical error dialog. A later
fresh-login result is recorded below. The user had also performed manual cleanup of an earlier
development association, so this is not proof of an untouched first installation.

After this test, the user agreed to move the packaged binary into `libexec/` to
make the launcher the obvious entry point. See the
[packaging decision](linux-tar-launcher-plan.md#decision-keep-the-packaged-binary-under-libexec).
The layout change was subsequently implemented and checked as described below;
the user-reported graphical result above still refers to the old layout.

### Distributed build identity

The versioned release package was built successfully. Inspection confirmed that
the build version agrees across the embedded binary string, `VERSION`,
`build-manifest.json` and archive filename. All packaged-file hashes, the archive
SHA-256 sidecar and the latest-build alias were verified. An isolated installation
with a substitute executable also confirmed metadata copying and removal.
Visual display of the longer version in the real UI remains a manual check.

### libexec package layout

The rebuilt release archive places the binary only at `libexec/gamenode`; the
root launcher and desktop entry remain the user-facing entry points. Isolated
checks with a capture executable covered exact callback forwarding, real GIO
dispatch, paths with spaces, relocation, portable cleanup, stable-path install
and upgrade from the managed flat layout. Cleanup preserved unrelated files in
`libexec`, and installation/uninstallation refused symlinked binary directories.
A missing internal binary produced an error instead of falling back to a stale
root binary. Archive file hashes, permissions and checksum were verified.

The user subsequently confirmed graphical startup and fresh browser login with
this layout as described below. Extract portable upgrades into a fresh directory,
since extracting tar archives does not remove obsolete files.

### Fresh browser login after uninstall

The user reported the following successful manual test of the updated release
package with the `libexec` layout:

1. Sign out inside GameNode and close the application.
2. Run the package's uninstaller to remove its protocol integration.
3. Double-click the launcher in the file manager.
4. Sign in through the browser, which requested permission to open GameNode
   using the registered protocol.
5. Complete the handoff and return to GameNode authenticated.

Reference environment remains Arch Linux, KDE Plasma 6.8.2, Wayland, Firefox
159.0 and kernel `7.2.14-zen1-1-zen`. The exact `VERSION` of the tested archive
was not supplied, so no precise artifact identity is asserted here.

This passes issue #2's primary end-to-end sign-in criterion and confirms automatic
protocol preparation after uninstall, rather than only restoring an existing
session. It is not a pristine OS/user installation or validation of other Linux
environments. Graphical error dialogs and the remaining unchecked manual cases
in the implementation plan still need acceptance.

## PC ports scope

The native Linux PC ports change (`add-linux-pc-port-catalog`) is covered by
automated checks on this host; its packaged acceptance is still open.

Automated:

- `cargo test --locked -p gamenode-app pc_ports` covers the catalog view, the
  platform rule, the Linux Install block until the folder picker exists, and the
  running platform's asset selection.
- `cargo test --locked -p gamenode-platform ports::` covers the plan hand-off,
  AppImage/zip/7z installs (including a recorded zip mode and an archive whose
  executable has no execute bit), cancellation, recovery and the launch identity.
- `cargo test --locked -p gamenode-core ports::` covers asset selection, the
  format lists, `.run` refusal and extensionless/architecture-suffixed
  executables.
- `pnpm --dir ui test --run` covers the catalog, the platform filter, the blocked
  Install reasons and the setup modal.

Still requires a native Linux packaged run, tracked in issue #28 since the
change was archived (formerly task 2.6):

- Install a native port from the user's own files and launch it from the library.
- Choose the install folder through the Linux picker.
- Confirm an AppImage, a zip and a 7z install end to end, including playtime and
  removal.
- Record the results here separately from the Windows acceptance.

WSL and isolated test directories do not establish these packaged results.

### User acceptance — 2026-11-29 (partial)

Reported by the project owner on branch `feat/linux-pc-port-catalog`; the exact
commit and whether the build was packaged or a development run were not
recorded.

- DevilutionX (Diablo) installed from its Linux AppImage release.
- Guided setup accepted the user's own Diablo data file, chosen by its exact
  path.
- The installed port ran.

Not reported yet: an archive (zip/tar) install, launching from the library
entry with playtime tracking, cancelling or quitting mid-install, and removing
the entry. Those items stay open in issue #28.

## Third-party plugins — pending installed-desktop acceptance

`add-third-party-plugins` was archived on 2026-11-29 with its installed-desktop
Linux acceptance open (tasks 18.2, 18.4 and 18.11). Fixture and focused native
evidence stays in the archived change's tasks. The remaining checks moved to
issue #29: the plugin MVP end to end, official providers unchanged across
third-party registry states, and disable/enable, update/rollback and restart
after uninstall in one running desktop.

## Steam execution facts — 2026-12-08

Recorded from the reference Linux install while implementing
`add-steam-linux-execution-view` (not a packaged release):

- `appinfo.vdf` v41 in the native and Flatpak roots; the `compat.vdf` `src` platform and the
  installed depots agree on the tested games.
- Dota 2 reported `native` + `sniper 3.0`; Stardew Valley reported `native` + `scout 1.0`;
  TBH: Task Bar Hero reported `proton` + `Proton-LayeredOverlay` with no native build.
- Baldur's Gate 3 is not installed on this machine, so its owned entry has no execution facts.
- No Steam file was modified. The discovery module has no network client; the plugin tests cover
  the unreadable and first-scan fallbacks. See `docs/steam-acceptance.md` for the full checklist.

## Steam runtime tracking — 2026-12-08

Built and run with Balatro open on the reference install while implementing
`fix-steam-linux-runtime-tracking`:

- The status bar named `Balatro` with its real elapsed time, never `Proton - Experimental` or
  `Steam Linux Runtime 4.0`.
- All 16 processes of the launched tree reported `steam:2379780`, so the game is identified from
  the layer's app id and not from an executable path.
- Steam Linux Runtime 4.0 and Proton 11.0 are no longer installed library entries.
- The saved execution facts were stale (`Proton 9.0-203`) while the live tree ran Proton
  Experimental, which is why tracking reads the live environment.
- Nothing under the Steam folder was written by GameNode. See `docs/steam-runtime-tracking.md`
  for the extraction rules and `docs/steam-acceptance.md` for the checklist.

## Steam appinfo v42 shards — 2026-12-21

Steam switched the appinfo cache to `appcache/appinfo/appinfo_XX.vdf` shards (v42, magic
`0x0756442a`), removing `appcache/appinfo.vdf`. The plugin now reads the shards and keeps the
legacy v41 fallback.

- The reference scan restored native execution facts for every installed native game: Dota 2
  `native` + `sniper 3.0`, Stardew Valley `native` + `scout 1.0`, Tavern Master `native` + `scout
  1.0`, and Oxygen Not Included `native` + `sniper 3.0` once its shard's variable-length entry
  tail was parsed; Proton games keep their tool names.
- `reads_the_reference_steam_library` and `reads_the_reference_steam_cache` pass against the live
  cache; the plugin's unit suite and Clippy pass with the new v42 fixtures.
