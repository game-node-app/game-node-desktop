# Changes to Blood's `ui` 0.0.23

This folder is a copy of `ui` from the Blood 0.0.23 toolchain (MIT, see `LICENSE`). Its tests and the
sources for other platforms are left out. To update it, copy
the new version and apply these changes again. The native libraries in `linux/third_party/wgpu/lib`
are downloaded by `scripts/gnb deps`.

| Topic | Change | Files |
|---|---|---|
| Frameless window | `WindowKind.Standard { frameless, caption_h, maximized }`: the app draws the title bar; resize borders, shadow, snapping and double-press-to-maximize stay native | `app/spec`, `app/runner`, `host/abi`, `win/shell_win.c`, `linux/{shell,wayland,x11}_linux.c` |
| Window control | `ui.window_command`, `window_state`, `window_frame`, `set_window_icon`, `main_window` (5 new host functions, 64 in total) | `window/shell`, `host/abi`, `ui_host_abi*.h`, the hosts |
| Saved place | A window with a saved place opens hidden, moves there, then shows, on each platform; upstream does this only on Linux | `app/runner` |
| Pointer | `Style.cursor` / `with_cursor`, `Scene.cursor_at`, two diagonal shapes and "not allowed"; the user's cursor theme on Linux, also when the Wayland compositor has no `cursor-shape-v1`. Upstream has the basic X11 cursors and the pointer-left event | `slab/slab`, `routing/routes`, `interaction`, the hosts |
| Wheel | One notch scrolls as far as in a browser of the same system; upstream has the wheel place from its own message | the hosts |
| X11 horizontal wheel | Buttons 6 and 7 reach `EV_SCROLL` with the pointer position; upstream accepted only buttons 4 and 5 | `linux/x11_linux.c` |
| Windows wheel smoke test | The pointer test derives expected wheel deltas from the Windows line settings, including `WHEEL_PAGESCROLL`, matching `wheel_notch_pt` | `win/smoke_shell_win.c` |
| Wheel over items | A wheel turn that an `on_input` handler passes goes to the next handler below, so a list scrolls with the pointer over its items | `step` |
| Buttons and keys | The hosts report the right and middle buttons (`UI_MOD_BUTTON_*`); on Linux every pointer event also carries the modifier keys, for Ctrl and Shift clicks | `ui_host_abi.h`, the hosts |
| Wide tables | `ui.ListAt.left` moves the rows of a virtual list sideways; in right-to-left lists the row is reflected first, then shifted left | `slab/fenwick`, `slab/layout` |
| Shortcuts | A shortcut that is a plain character or an editing key does not take it from a text field | `step` |
| Field selection | Single-line text fields support click-drag, Shift+click, double-click (word + word-drag) and triple-click (line) pointer selection | `routing/ephemera`, `slab/field`, `step` |
| Clipboard read | Windows reports failure when the paste buffer is too small, so the text-field retry reads the grown clipboard instead of accepting truncated text | `win/shell_win.c`, `win/smoke_shell_win.c` |
| Text scaling | Default button/editor insets scale with the control; field caret/selection/preedit marks are emitted in presented space without scaling twice; field slide, hit testing and layout lint use composed presentation scale; layout lint compares wrapped height and text shifts in presented units; custom `Font.line_height` pitch and untrimmed baseline apply on desktop native rendering, admitting contracted untrimmed lines by their allocated line box | `slab/{layout,field}`, `routing/routes`, `gpu/{encode,paint_rect}`, `inspect/layout_lint`, `ui_clips.h`, `linux/text_linux.c`, `win/text_win.c` |
| Motion scale and direction | Retained X tracks and pinned targets convert when direction flips; active size-track samples normalize to window units on capture; morph snapshot dimensions and velocities convert from window space to local units on resume, and resumed X/Y offsets invert parent scale/stretch and anchors; replacement ghosts copy both presentation scales | `slab/motion`, `routing/projection`, `motion/{morph,size}` |
| Desktop text measurement | Linux and Windows measurement adapters decode the low-byte face slot from packed measurement keys, preserving features for hosts that support them | `linux/shell_linux.c`, `win/shell_win.c` |
| Modal focus: Tab | While a modal is open, Tab and Shift+Tab stop only at controls in the subtree of the top one. A modal is a container with `overlay` and `blocks_input` that covers the window. Its own `decorative` hit areas (the backdrop that closes it) are not stops. Controls over the modal, such as those of a toast, stay usable with the pointer. Upstream collected every button that the modal did not cover | `routing/routes` (`is_tab_stop`, `Routing.prepare_at`) |
| Modal focus: trigger | The scene keeps the open modals and the control that had the focus when each one opened. A new modal takes the focus from what is behind it; when it closes, the control gets the focus back, unless something else has it or asked for it, or the control is gone, off or out of view. If modals close together, the trigger of the lowest one gets it; a modal that replaces another (menu to dialog) takes over its trigger. The ring shows only if the last input was a key. `FocusScopeStack` in `layers` is not used: it keeps node numbers, which change with each draw | `routing/{routes,ephemera}` (`sync_modal_focus`, `by_pointer`), `step` (`follow_modal_focus`) |
| Identity | `Id.raw()` / `Id.from_raw()` | `ui` |
| Program icon | The window class uses icon resource 1 of the program | `win/shell_win.c` |
| Pictures for tests | `UI_HEADLESS_STILL=1` with `--headless-render`: no made-up input, 10 ms for each frame | `linux/shell_linux.c` |
| Memory: glyph atlas | Only the used rows of the atlas are cleared, marked and uploaded; on Windows the upload buffer starts at 128 rows and grows, and the shape cache holds 24576 glyphs and 131072 text bytes | `win/{text_win,d3d12_win}.c`, `linux/text_linux.c` |
| Memory: frame buffers | The Direct3D upload rings start small and grow to the old maximum on demand (`ring_room`) | `win/d3d12_win.c` |
| Memory: pictures | One upload buffer serves every picture, instead of a new one for each; buffers over 512 KiB are released after the upload finishes so artwork/card peaks do not stay pinned | `win/d3d12_win.c` |
| Memory: swap chain | `SWAPCHAIN_BUFFERS` reduced from 3 to 2 for desktop VSync (`Present(1, 0)`), saving one full HiDPI backbuffer | `win/d3d12_win.c` |
| Memory: Vulkan only | The wgpu instance on Linux enables only the Vulkan backend (`WGPUInstanceExtras.backends`). The adapter was always a Vulkan one; with all backends, wgpu-native also started GL through EGL and loaded a second driver, with its own threads, that nothing used | `linux/wgpu_linux.c` |
| Build | The `batches:` entries are removed: their paths only exist in Blood's own repository. The Linux library path `$ORIGIN/lib` comes from `scripts/blood-clang`, because Blood refuses it in `ld_flags` | every `package.blood` |

Known defect: on Windows, at 150 % scale, a placeholder cover can show three almost black pixels at
the left of its title. The cause is probably in the Direct3D shader; a fix needs `dxc` to build
`win/shaders_dxil.inc` again.
