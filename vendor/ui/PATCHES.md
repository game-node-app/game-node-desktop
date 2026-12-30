# Changes to Blood's `ui` 0.0.26

This folder is a copy of `ui` from the Blood 0.0.26 toolchain (MIT, see `LICENSE`). Its tests and the
sources for other platforms are left out. The native libraries in `linux/third_party/wgpu/lib`
are downloaded by `scripts/gnb deps`.

## What belongs here

A change belongs here only if GameNode uses it, and each one makes the next update more difficult.

- Do not fix a defect of Blood that no screen of GameNode shows. Report it to Blood. This is also the
  answer to a review comment on code that is the same as in Blood.
- Remove a change when Blood has the same function, or when GameNode does not use it any more.
- Add code next to the code of Blood. Do not move, rename or format the code of Blood.
- Give each change a row in the table below.

## Update to a new version

Merge the changes between the two versions into this folder, from the top of the repository:

```sh
old=0.0.26 new=0.0.27 tmp=$(mktemp -d)
for v in $old $new; do git clone -q --depth 1 --branch v$v https://github.com/anomalyco/blood $tmp/$v & done; wait
git ls-files vendor/ui | while read -r f; do
  a=$tmp/$old/pkg/${f#vendor/} b=$tmp/$new/pkg/${f#vendor/}
  if [ ! -f "$a" ]; then continue                 # a file of GameNode
  elif [ ! -f "$b" ]; then echo "removed: $f"
  elif cmp -s "$f" "$a"; then cp "$b" "$f"        # no change of GameNode in it
  else git merge-file -q --diff3 "$f" "$a" "$b" || echo "conflict: $f"; fi
done
diff -rq $tmp/$old/pkg/ui $tmp/$new/pkg/ui | grep "^Only in $tmp/$new"   # new files
```

Then:

1. Solve the conflicts. If Blood now does the same thing, take the version of Blood.
2. Copy the new files that the package needs: no tests, and no `android`, `ios`, `web` or `terminal`.
3. Compare `diff -ru $tmp/$new/pkg/ui vendor/ui` with the table. Each difference must have a row.
4. Change the version in this file and in the places that `git grep -F "$old"` shows. The setup action of
   the CI also needs the commit and the SHA-256 values.
5. Run the checks of `AGENTS.md`, build for Windows, and look at the screens of `gn.demo`.

## Changes

| Topic | Change | Files |
|---|---|---|
| Frameless window | `WindowKind.Standard { frameless, caption_h, maximized }`: the app draws the title bar; resize borders, shadow, snapping and double-press-to-maximize stay native | `app/spec`, `app/runner`, `host/abi`, `win/shell_win.c`, `linux/{shell,wayland,x11}_linux.c` |
| Window control | `ui.window_command`, `window_state`, `window_frame`, `main_window` (4 new host functions) | `window/shell`, `host/abi`, `ui_host_abi*.h`, the hosts |
| Fullscreen on a display | `ui.WindowHost.fullscreen_on(host, display)` (64 host functions in total) enters fullscreen on a named display, or moves an already fullscreen window to it, on Wayland (`wl_output` v4 name, unsetting and re-setting fullscreen with a `wl_display_sync` fence so KWin moves it without stale configures exiting fullscreen), X11 (`_NET_WM_FULLSCREEN_MONITORS`, matched by EDID/connector and falling back to the window's current monitor for unknown names), and Windows (`HMONITOR` matched by device name or interface path, preserving DPI scale across monitors) | `host/abi`, `ui_host_abi_gen.h`, `linux/{shell,wayland,x11}_linux.c`, `linux/shell_linux.h`, `win/shell_win.c` |
| Saved place | A window with a saved place opens hidden, moves there, then shows, on each platform; upstream does this only on Linux | `app/runner` |
| Pointer | `Style.cursor`, `Scene.cursor_at`, two diagonal shapes and "not allowed"; the user's cursor theme on Linux, also when the Wayland compositor has no `cursor-shape-v1`. Upstream has the basic X11 cursors and the pointer-left event | `style`, `routing/routes`, `host/abi`, the hosts |
| Wheel | One notch scrolls as far as in a browser of the same system; on X11 also the horizontal wheel (buttons 6 and 7). On Windows, Blood reads the lines setting; only the points for each line differ (`ui_win_wheel_delta_pt`) | the hosts |
| Wheel over items | A wheel turn that an `on_input` handler passes goes to the next handler below, so a list scrolls with the pointer over its items | `step` |
| Buttons and keys | On Linux every pointer event also carries the modifier keys, for Ctrl and Shift clicks | `linux/{shell,wayland,x11}_linux.c` |
| Wide tables | `ui.ListAt.left` moves the rows of a virtual list sideways | `slab/fenwick`, `slab/layout` |
| Shortcuts | A shortcut that is a plain character or an editing key does not take it from a text field | `step` |
| Field selection | Single-line text fields support click-drag, Shift+click, double-click (word + word-drag) and triple-click (line) pointer selection | `routing/ephemera`, `slab/field`, `step` |
| Modal focus: Tab | While a modal is open, Tab and Shift+Tab stop only at controls in the subtree of the top one. A modal is a container with `overlay` and `blocks_input` that covers the window. Its own `decorative` hit areas (the backdrop that closes it) are not stops. Controls over the modal, such as those of a toast, stay usable with the pointer. Upstream collected every button that the modal did not cover | `routing/routes` (`is_tab_stop`, `Routing.prepare_at`) |
| Modal focus: one stop for a group | `View.skip_tab` marks a control where Tab does not stop while a modal is open; the arrow keys, a click and `Effect.Focus` still reach it. The grid of the window "Game pictures", the scroll bars and the areas that take the wheel use it | `view`, `routing/routes` |
| Modal focus: trigger | The scene keeps the open modals and the control that had the focus when each one opened. A new modal takes the focus from what is behind it; when it closes, the control gets the focus back, unless something else has it or asked for it, or the control is gone, off or out of view. If modals close together, the trigger of the lowest one gets it; a modal that replaces another (menu to dialog) takes over its trigger. The ring shows only if the last input was a key. | `routing/{routes,ephemera}` (`sync_modal_focus`, `by_pointer`), `step` (`follow_modal_focus`) |
| Focus out of view | `Effect.Focus` or `Input.Focus` on a control that a `Scroll` container hides first scrolls the container to it. Upstream drops the focus. Page Up and Page Down scroll the tallest `Scroll` in reach by 85 % of its height when no shortcut takes them; upstream ignores them. Without this, the lower part of a long page needs a pointer, because Tab stops only at visible controls | `step` (`reveal_control`, `page_key`) |
| Panels that move in | `Style.enter_with_parent`: `fade_enter` and `enter_dy` also run for a node whose parent is new. Upstream moves only the topmost new node, but a layer of GameNode must cover the window and be opaque from its first frame, or it is not a modal and takes the wrong trigger; so only the panel inside moves. `fade_enter` starts just above zero and not at zero, because a clear control has no routes: a field that gets the focus when its window opens would lose it | `style`, `slab/motion` |
| Identity | `Id.raw()` / `Id.from_raw()` | `ui` |
| Memory: glyph atlas | Only the used rows of the atlas are cleared, marked and uploaded; on Windows the upload buffer starts at 128 rows and grows | `win/{text_win,d3d12_win}.c`, `linux/text_linux.c` |
| Memory: frame buffers | The Direct3D upload rings (quads, glyphs, clips, strokes) start small and grow to the old maximum on demand (`ring_room`). Triangles and images have their own growing buffers in Blood; picture uploads use Blood's async upload ring and deferred retirement | `win/d3d12_win.c` |
| Memory: swap chain | `SWAPCHAIN_BUFFERS` reduced from 3 to 2 for desktop VSync (`Present(1, 0)`), saving one full HiDPI backbuffer | `win/d3d12_win.c` |
| Memory: Vulkan only | The wgpu instance on Linux enables only the Vulkan backend (`WGPUInstanceExtras.backends`). The adapter was always a Vulkan one; with all backends, wgpu-native also started GL through EGL and loaded a second driver, with its own threads, that nothing used | `linux/wgpu_linux.c` |
| Memory: Linux swapchain, buffers & idle trim | On Linux, `desiredMaximumFrameLatency` is set to 2, initial quad/tri/stroke buffers start at 512/256/256 and grow on demand, and when the last window closes (`release_instance` drops to 0, e.g. close to tray) cached HarfBuzz/FreeType measurement faces are released and `malloc_trim(0)` returns freed heap arenas to the OS | `linux/wgpu_linux.c` |
| Fractional scale on Wayland | With `wp_fractional_scale_manager_v1` and `wp_viewporter`, a window draws at the exact scale of the compositor, such as 1.5, and keeps `buffer_scale` 1. Before, it drew at the next whole scale and the compositor made the picture smaller. Without both globals the whole scale stays in use. The bindings in `linux/third_party` are `wayland-scanner` 1.26.0 output from wayland-protocols 1.45 | `linux/{wayland,shell,protocols}_linux.c`, `linux/shell_linux.h` |
| Build | The `batches:` entries are removed: their paths only exist in Blood's own repository. The packages of the toolchain (`abi`, `color`, `gpu`, `motion`) have `source: .Blood`. The Linux library path `$ORIGIN/lib` comes from `scripts/blood-clang`, because Blood refuses it in `ld_flags` | every `package.blood` |

Known defect: on Windows, at 150 % scale, a placeholder cover can show three almost black pixels at
the left of its title. The cause is probably in the Direct3D shader; a fix needs `dxc` to build
`win/shaders_dxil.inc` again.
