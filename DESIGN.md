# GameNode Desktop design

This is the visual and interaction guide for GameNode Desktop.

- **Design source:** the **Version 3.0** page (`3994:677`) of the
  [GameNode Figma file](https://www.figma.com/design/ikcThguwowTdynGz0L2YkS/GameNode?node-id=3994-677),
  and the section **Menus · Premium v2 (Sam)** (`4987:10202`) for settings and dialogs.
- **Code:** colours, radii and shadows in `packages/uikit/theme.blood`; controls in `controls.blood`;
  menus, cards and modals in `surfaces.blood`; screens in `packages/views`.
- **To look at it:** `scripts/gnb build gn.demo --dev` builds every screen with fictional data.
  `gn.uikit_gallery` shows the controls.

When this document and the code disagree, fix whichever one is wrong in the same change.

**How to read it.** A sentence with "do not", "never", "always" or "must" is a rule, and it gives its reason. All
the rest describes the app as it is now: sizes, tables, pages. That is a start, not a limit. A design that needs
another size, step or part may add it, in the theme or in `gn.uikit`, and here. Something that this document does not
mention is not forbidden. When a rule makes the app worse for its user, say so and propose to change it.

---

## 1. Principles

1. **A native program with GameNode's look.** Figma screens show the web product (feeds, reviews,
   profiles, premium, social). Desktop takes their visual treatment only. A feature does not ship
   because it appears in a reference frame.
2. **The library comes first.** Covers and titles carry the colour, and the UI around them stays
   dark and quiet. Quiet is not lifeless: it answers each action, with depth, hierarchy and motion (section 7).
3. **Keyboard first.** Every action works from the keyboard, and the focus ring shows while the user
   works with the keys.
   Desktop idioms are expected: context menus, multi-select, resizable panes and remembered layout.
4. **Dense but readable.** Most text is 12–14 px, and one large title or figure leads each page or card, so that
   the eye has a place to start. Panels sit edge to edge, separated by 1 px borders.
5. **One accent.** Brand orange `#F15025` marks the primary action, the current selection and focus.
   More accents would hide what is active. Colour with a meaning is welcome: status colours, a bar of play time,
   and the `HUE_*` of the charts of Insights.
   A ground is one flat colour. Do not add gradients as decoration. A gradient has a job in these places: a dark veil that
   keeps text readable over a picture, a missing cover, the avatar, and the ground of a Big Picture hero without artwork.
6. **Dark only.** The app has no light theme or theme switcher, so a screen needs no second set of colours.
7. **Never block the UI thread.** Loading, scanning and syncing appear as inline status, never as a
   frozen window.
8. **Nothing pushes the page.** What starts, ends or arrives without an action of the user never pushes the
   content of a page. It has a place of its own that is always there, or it floats over the page.
   This is about the place of the content, not about animation: see *Motion* in section 7.

---

## 2. Colour

All values are sRGB. The constants are in `packages/uikit/theme.blood`.

| Role | Value | Constant | Use |
| --- | --- | --- | --- |
| Primary, accent | `#F15025` | `COLOR_PRIMARY` | Primary button, selection, focus |
| Primary hover | `#F3623B` | `COLOR_PRIMARY_HOVER` | Primary button under the pointer |
| Tertiary | `#872C13` | `COLOR_TERTIARY` | Primary button while pressed |
| Window background | `#161616` | `COLOR_BACKGROUND` | Library area |
| Canvas | `#0B0B0B` | `COLOR_CANVAS` | Modal body, inputs in modals |
| Chrome | `#111111` | `COLOR_CHROME` | Top bar, sidebar, settings navigation |
| Secondary | `#1A1A1A` | `COLOR_SECONDARY` | Detail pane, cards |
| Raised | `#222222` | `COLOR_RAISED` | Selected navigation item, secondary button |
| Surface | `#262525` | `COLOR_SURFACE` | Hover fill, badges, empty covers |
| Tooltip | `#2E2E2E` | `COLOR_TOOLTIP` | Fill of a tooltip |
| Switch track, off | `#2E2E2E` | `COLOR_SWITCH_TRACK_OFF` | Switch that is off or disabled |
| Chrome border | `#202020` | `COLOR_CHROME_BORDER` | Line under the top bar |
| Subtle border | `#2A2A2A` | `COLOR_BORDER_SUBTLE` | Dividers, card and input borders |
| Overlay border | `#333333` | `COLOR_BORDER_OVERLAY` | Menus, popovers, modals, toasts |
| Floating border | `#3A3A3A` | `COLOR_BORDER_FLOATING` | Selection bar, line above the save bar in settings |
| Menu line | `#424242` | `COLOR_BORDER_MENU` | Lines between the items of a menu |
| Strong border | `#4A4A4A` | `COLOR_BORDER_STRONG` | Border under the pointer, empty check box |
| Primary text | `#FFFFFF` | `COLOR_TEXT_PRIMARY` | Titles, primary button labels |
| Default text | `#D9D9D9` | `COLOR_TEXT_DEFAULT` | Body text and controls |
| Secondary text | `#ADADAD` | `COLOR_TEXT_SECONDARY` | Descriptions, ghost buttons |
| Dimmed text | `#808080` | `COLOR_TEXT_DIMMED` | Metadata, counts, placeholders |
| Muted text | `#7A7A7A` | `COLOR_TEXT_MUTED` | Group headers, switch knob that is off |
| Text on primary | `#EDEDED` | `COLOR_ON_PRIMARY` | Counts on an orange fill |
| Brand | `#F15025` | `COLOR_BRAND` | Logo colour: text links, selection and focus of tiles and rows |
| Brand hover | `#F36742` | `COLOR_BRAND_4` | Text link under the pointer |
| Success | `#3DD68C` | `COLOR_SUCCESS` | Signed in, matched, running, saved |
| Warning | `#F5A524` | `COLOR_WARNING` | Ambiguous match, sync failure, unsaved changes |
| Danger | `#E5484D` | `COLOR_DANGER` | Destructive actions, errors |
| Scroll bar | `#FFFFFF` | `COLOR_SCROLLBAR` | Thumb, with `SCROLLBAR_THUMB_ALPHA` (0.22) or, under the pointer, `SCROLLBAR_HOVER_ALPHA` (0.4) |
| Shade | `#000000` | `COLOR_SHADE` | Veils over pictures, with `rgba` |
| Chart hues | `#FFC857`, `#FF8A5C`, `#F2708A`, `#5B8DEF`, `#4CC9F0`, `#2DD4BF`, `#3DD68C`, `#8A9BB8` | `HUE_GOLD`, `HUE_CORAL`, `HUE_ROSE`, `HUE_BLUE`, `HUE_SKY`, `HUE_TEAL`, `HUE_GREEN`, `HUE_SLATE` | Charts, one meaning for each hue in a card, always with a name or a value beside it |

- `subtle(colour)` gives the quiet tint of a status colour (`SUBTLE_ALPHA`, `1F` alpha, about 12 %, the value in Figma).
- The GPU mixes colours in linear light, and Figma mixes encoded values. Use `rgba`, `over`, `veil` and
  `scrim` from the theme for transparent colours, and `faded` for opacity, so that the result looks as in Figma.
- `gradient_avatar()` goes from `#F15025` to `#872C13`. It fills the avatar only.
- Pair a status colour with an icon or text. Colour alone is never the only signal.
- The switch knob that is off is `#7A7A7A`, not the `#1D1D1D` of the source, which has a contrast of
  only 1.2:1 against its track. The minimum is 3:1 (WCAG 1.4.11).

---

## 3. Typography

**Roboto** is part of the program and never loads from the network. Text takes an `Ink` (size, weight,
colour). A line without a height of its own is 1.4 times its size.

| Style | Size, weight | Use |
| --- | --- | --- |
| Lead of a page | 20–28, semibold or bold | Name of a page, a game or a period; the result of an Insights card |
| Section title | 18, semibold | Title of a card on Home and Insights |
| Dialog title | 17, semibold | Questions (`confirm`) |
| Modal title | 16, semibold | Header of a modal, empty states |
| Value | 15, semibold | Figures in stat cards |
| Body | 14, regular or semibold | Navigation, buttons, rows |
| Description | 13, regular or semibold | Notices, menus, help text |
| Small | 12 | Store name, play time, counts, field labels |
| Group header | 10–11, semibold, upper case, spaced | "YOUR SPACE", labels of figures |

- Large figures, such as the time in a recap, may be larger than this table. Big Picture has its own inks in `BpMetrics`.
- Letter spacing is only for upper-case labels (`label_caps`): 0.8 px (`LETTER_SPACING_LABEL`) for group headers,
  0.6 px (`LETTER_SPACING_OVERLINE`) for labels of figures, headings in menus and table headers.
- A line that does not fit ends with an ellipsis. Titles in tiles have two lines at most.

---

## 4. Spacing, radii and elevation

- The usual spacing steps are 8, 10, 12, 16, 20, 24 and 32 px. Smaller ones, 2–6 px, keep together what belongs together:
  the parts of a control, or a title and its line below.
- Take radii from the table below. The right column gives examples: choose by the size of the box, not by its name. For pills, circles and bars, `radius_round(height)` gives half the height.
- Buttons are 36 px high, and 32 px in toolbars, rows and most pages. Icon buttons are 28 px, from 24 to 36 px where needed.
- Borders separate panels, and a shadow tells that a layer floats. `shadow(style, token)` adds it.
- Sizes are logical pixels. The system scale applies to all of them.

| Radius | Constant | Use |
| --- | --- | --- |
| 2 px | `RADIUS_XS` | Small marks and tags, the smallest covers |
| 3 px | `RADIUS_THUMB` | Small covers in rows |
| 4 px | `RADIUS_SM` | Buttons, check boxes, key labels |
| 5 px | `RADIUS_SEGMENT` | Segments inside a segmented control |
| 6 px | `RADIUS_CONTROL` | Icon buttons, inputs, navigation and menu items, tooltips |
| 8 px | `RADIUS_MD` | Cards, tiles, notices, menus, toasts |
| 10 px | `RADIUS_POPOVER` | Popovers, command palette, selection bar |
| 12 px | `RADIUS_DIALOG` | Modals and questions |
| 16 px | `RADIUS_LG` | Large boxes, such as the note about a missing match |

Shadows use the values of CSS: vertical offset, blur, alpha.

| Shadow | Constant | Use |
| --- | --- | --- |
| 10, 28, 0.45 | `SHADOW_NOTIFICATION` | Toasts |
| 12, 32, 0.5 | `SHADOW_TOAST` | Menus, selection bar |
| 16, 40, 0.55 | `SHADOW_POPOVER` | Popovers |
| 20, 48, 0.55 | `SHADOW_DIALOG` | Modals, command palette |
| 24, 64, 0.6 | `SHADOW_ALERT` | Questions (`confirm`) |

---

## 5. Layout

```
┌ Top bar · 48 px · drag area ──────────────────────────────────────────────────┐
├──────────────┬───────────────────────────────────────────┬────────────────────┤
│ Sidebar      │ Toolbar: search, filters, view            │▏Detail pane        │
│ 160–360 px   ├───────────────────────────────────────────┤▏260–520 px         │
│ (72 closed)  │ Library: grid or list                     │▏                   │
│              │ (a message floats over its lower edge)    │▏                   │
├──────────────┴───────────────────────────────────────────┴────────────────────┤
└ Status bar · 26 px · optional ────────────────────────────────────────────────┘
```

- **Top bar.** The program draws the title bar and its window buttons. The empty parts move the window.
  At the right, one state tells if the app is syncing, checking or up to date. It has a fixed width, and it opens a
  popover with the check of each store and folder. Background work shows there and in the status bar, not in the page.
- **Sidebar and detail pane.** The user can resize both; the engine keeps the widths in the layout.
- **Pages.** The entries below describe the present pages. The behaviour is in `openspec/specs`. Home, library, Insights and sign-in take the same place in the middle. The app opens with Home, unless
  the user chose a part of the library in the settings. Home shows the last game first, then the draw ("What do I
  play now?"), then the last games. It has one Primary button: Play of the last game.
- **Wide windows.** More room shows more parts side by side, and does not stretch text and pictures
  without end. Home has one column, two
  from 1180 px of room, and three from 1600 px: the last game with the recent games, then the draw with the
  last 7 days, then the last sessions. Columns have a maximum width, and past it the page stays in the middle.
- **Diary.** Each game has one: its sessions, achievements, captures, notes and save copies, the newest day
  first. One card holds everything of one session. "Back" returns to the page that opened it. A note is one
  line that Enter saves; a deleted note can come back from the toast. A session that ended has a menu to change its
  length or to delete it, which the toast takes back too.
- **Your month, your year** (`views/summary.blood`). One page for both, with the bars of the last 7 days: only the
  longest bar has its number. The info button beside the title tells that it counts the sessions of this computer, and since when. "More than" and
  "less than" compare whole periods only. In the first week of a month Home offers the last one in one quiet card
  below the last game.
- **Insights** (`views/insights.blood`). It stands below Home in the sidebar. Home links to it from the last 7 days, and offers it once in the quiet card of the summary when there is enough play. `segments` choose Stories, Achievements or Backlog; each part starts with one large card on one flat colour, and two cards stand side by side when there is room.
  The answer comes first, as a picture and a few words: covers on a shelf, one square for each achievement or week, a cover
  on its way to the end of its story, a tile as wide as its game is large. What a card counts and leaves out opens
  from its info button. With too little data a card says what it needs, with a bar for what is there, and shows no result.
  The fingerprint has one colour for each part of the day (night, morning, afternoon, evening) and more light for more play; the chosen cell has its value as text
  below it. It is one stop for Tab, and the arrow keys move inside it. Left and Right move on a shelf, Up and Down in a
  list. Long lists have virtual rows and six of them show. The words describe the play, never the person. An estimate says
  that it is one, and no card removes a game.
- **Without an account.** The whole app works. A reason to sign in is one quiet card on Home and one entry in
  the sidebar, never a window that stops the user.
- **Grid.** Tiles are 140, 172 or 216 px wide (small, medium, large) and 227, 270 or 329 px high with their text, with 16 px
  between them. The cover in them is 3:4.
- **List.** Rows are 52 px high. The table scrolls sideways when the window is narrower than its columns.
- **Virtual rows.** The library and long lists draw only the rows that the window shows.

---

## 6. Components

Use what `gn.uikit` has before you create something new.

| Need | Use |
| --- | --- |
| Large work area (settings, tools, saves) | `modal`: drag by the header, resize by the corner, 960×720 px by default and never larger than the window |
| Question or short warning | `confirm` |
| Menu, context menu | `menu` with `MenuItem` |
| Panel at a control | `popover` |
| Result of an action | A toast: bottom of the window, never takes focus. It ends by itself after 6 seconds; an error or work in progress stays |
| A rating | `stars`, with half stars; the value stays next to it as text |
| Condition that stays | `floating_notice` over the lower edge of the page, which adds its height to the end of the scroll; `callout` in a dialog |
| Background work | The state in the top bar and its popover |
| Nothing to show | `notice` or `empty_state` with the next action |

- These layers already do focus, Escape and stacking. Escape closes only the top layer.
- **Buttons** (`button`): Primary for the one main action of a surface, Secondary for alternatives, Ghost for
  low emphasis, Danger only to confirm a destructive action. An `icon_button` always has a label.
- **Sending something to GameNode.** Nothing is picked in advance, except the one item that the user clicked. The
  window tells what leaves the computer and who sees it. A send can go on in the background.
- **The picture of a session** (`views/recap_card.blood`) is 1280×720 px: logo, cover, time and achievements over the
  first capture or the artwork of the game.
- **The picture of a month or a year** (`views/summary_card.blood`) has the same size: logo, period, time and
  achievements, and below them up to five covers with their times.
- When an action is not available now, but the user can change that (sign in, close the game, wait), keep the button visible and
  disabled, and give the reason near it. When it can never apply to this item, such as Uninstall for a game that is not
  installed, leave it out.
- **The cloud** is a group of its own, apart from the copies on this computer, and the provider is a row in it with its name.
  Texts say "the cloud" and name the provider only where it matters: its sign-in, its space, a connection that fails.
- **Settings** apply at once, except text fields, which show "Unsaved changes" with Discard and Save.
- **Game pictures** (`views/pictures.blood`) is a `modal` of 880×640 px without a footer, because a choice applies at once. Covers are 3:4 with
  their name below; artworks are 16:9, and only the default, the picture of the user and a current choice have a tag inside. The selected
  picture has the brand border and a check. A picture that downloads has a veil, and the former one stays selected until the end.
- **MangoHud** (`views/hud.blood`) is a `modal` of 880×640 px without a footer. The mode is at the top, and the state of the store is a `callout` below it with one main action.
  The controls are at the left and the preview at the right; below 760 px the preview goes above them. The preview has the colours of MangoHud, not of this
  document, and a screen reader hears one picture.
- **MangoHud in Big Picture** (`views/bp_hud.blood`) reuses the preview inside a 16:9 stage, with the controls at the right and a details card on
  ultrawide; it is described in section 12.
- **A grid of choices** is one stop for Tab; the arrow keys, Home and End move inside it. Mark the other tiles with `View.skip_tab`.
- **Covers** decode in a worker. A missing cover shows a placeholder with the title, and the layout does not
  move when the picture arrives.

---

## 7. States

| State | Treatment |
| --- | --- |
| Hover | One surface step lighter |
| Pressed | Primary goes to `COLOR_TERTIARY`; other controls keep the hover fill |
| Focus | A brand ring; inputs change their border |
| Selected | Quiet accent fill with a brand border or text |
| Disabled | Faded, "not allowed" pointer, and a reason when the cause is not clear |
| Busy | The control shows a turning mark and keeps its size and place; progress is inline, never over the whole window |
| Error | Danger text at the field or in a toast; the other content stays usable |

### Motion

Motion shows where a thing comes from and where the focus goes. It is short, it never delays an action, and a
new input takes over in the middle of it. Everything comes from `packages/uikit/motion.blood`; do not write
durations or curves in a screen.

| What | How | Helper |
| --- | --- | --- |
| A page, a pane, a picture that has loaded | Fades in; a page also rises a little | `arrive(rise)`, `appear()` |
| A menu, a dialog | The panel rises 8 px and fades in, the dark ground fades | `layer`, `layer_center` |
| A switch, a selected item, a progress bar | Goes to its new colour, place and size (0.2 s) | `settle(style)` |
| Focus ring, line under the tabs (Big Picture) | One mark that glides from the last control to the next | `bp_ring`, `v.shared` |
| Drawers and lists that follow the focus (Big Picture) | Slide | `glide(v, name, target)` |

- **Reduce motion** (`big_picture_reduce_motion`) turns all of it off, in Big Picture and in the desktop window.
  `App.motion` gives it to the UI engine, so a screen has nothing to check.
- A layer itself must cover the window and be opaque from its first frame, or it is not a modal and Tab leaves
  it. Animate only the panel inside (`enter_with_parent`) and the ground.
- Use `fade_exit` only for what lies over everything, such as a toast: what goes away is drawn over all the rest.
- Do not animate the wheel or the scroll bar, nor anything that follows the pointer, such as a part whose place
  comes from the width of the sidebar. The UI engine
  changes a hover colour at once; it has no transition for that yet.
- An app at rest draws no frames, because they cost battery and memory. So motion ends. Only the turning mark of work
  in progress repeats, and it stops with the work.
- The table is what exists now. Add motion where it helps, with a helper in `motion.blood`.

---

## 8. Icons and brand

- **Icons** are Tabler paths in `packages/uikit/icons.json`; run `scripts/gnb icons` after a change.
  Sizes: 12 px in tiles, 14–16 px in buttons, menus and navigation, 18 px in row tiles.
- **Wordmark:** `packages/uikit/assets/gamenode-logo.svg` is the exact Figma export. Keep its 72.8:28 ratio and
  do not redraw or recolour it.

---

## 9. Accessibility

- Every action can be reached and used from the keyboard, and the ring shows where the focus is. `Ctrl+,` opens settings.
  Page Up and Page Down move a long page, and a control that gets the focus comes into view.
- Modals keep the focus inside, and give it back to the control that opened them.
- Default text on the background has a contrast of about 12.8:1. Dimmed text has 4.6:1, but only 3.9:1 on
  `COLOR_SURFACE`: use default text there.
- Icon-only controls and states have a text for screen readers.
- Do not fix the height of a box whose text can wrap.

---

## 10. Content and languages

- All texts are in `packages/i18n/texts.json`, in English and Brazilian Portuguese; run
  `scripts/gnb texts` after a change. The system language decides, with English as the fallback, and the
  user can choose in settings.
- Portuguese is 20–30 % longer than English. Labels wrap or end with an ellipsis; they never overflow.
- Use few words. A title or a label that is clear stands alone: add a help line only for a consequence, a limit or a choice
  that the label does not tell. Do not repeat the title of a page below it. A longer explanation opens from an info button.
  Keep the words about lost data, privacy and permissions.
- Show game titles, collection names and store data exactly as received.
- Use sentence case for buttons and titles. Upper case is for group headers and labels of figures.
- Errors say what happened and what to do next. Do not show a raw error code as the main message.

---

## 11. Figma reference map

File key `ikcThguwowTdynGz0L2YkS`. Use these frames for visual treatment only: the web product has features that
the desktop does not. They are a source of ideas, not a gate, and a desktop part without a frame needs no permission.

| Node | Name | Borrow | Ignore |
| --- | --- | --- | --- |
| `3994:677` | Version 3.0 page | Tokens, chrome, cards, buttons | — |
| `4945:752` / `4945:758` / `4945:728` | Semantic / Dimensions / Primitives variable collections | All core tokens | — |
| `4330:1986` | Top Bar | Height, padding, chrome fill and border, wordmark | Search and notification icons |
| `4331:3200` | Button / Primary | 36 px height, 24 px inline padding, 14/700 label | — |
| `4330:3082` | Cards / Info Card | 8 px padding, label-over-value pattern | — |
| `4330:1930` | Game Info · Overview | Detail layout: cover, metadata cards, Play row | Reviews, tabs, social, achievements as web features |
| `4117:3918` | Home | Cover rhythm, dark canvas | Feed, trending, blog |
| `4987:10202` | Menus · Premium v2 (Sam) | Settings modal structure, nav item, section, card, row, switch, pill, kbd, alert, toast | Premium, profile editing, notifications, MCP, privacy, appearance content |
| `4856:3048` | Configurações (Sam) / Tokens | Raised, subtle-border and status tokens | — |
| `5356:677` (`6597:7605`–`6603:8182`) | Desktop · Tela grande (04–10) | Fullscreen Big Picture layout, focus ring, controller glyphs, OSK, drawers, states, ultrawide side panels | — |

---

## 12. Big Picture mode (Tela grande)

Big Picture is a fullscreen, controller-first presentation of the same `Snapshot` and `Command`
contract (`packages/uikit/big_picture.blood` and `packages/views/bp_*.blood`).

- **Canvas and surfaces:** Base canvas `#0B0B0B` (`COLOR_CANVAS`), drawers and setting rows `#111111`
  (`COLOR_CHROME`), keys and raised tiles `#222222` (`COLOR_RAISED`), focused/secondary fills `#262525`
  (`COLOR_SURFACE`), primary action and focus ring `#F15025` (`COLOR_PRIMARY`).
- **Focus ring:** 4 px orange ring with a 4 px gap around the focused control (`bp_ring`),
  reserved in layout so nothing shifts when focus moves. Covers never scale on focus.
- **Responsive scale (`BpMetrics`):** Base design is 1920×1080 (`scale = min(w/1920, h/1080)`, or
  `h/1080` on ultrawide ratios ≥ 2.0 such as 3440×1440). Text size preference (`Default`, `Large`,
  `ExtraLarge`) multiplies typography independently, and safe margin (`0–10%`) adds edge padding for
  TV overscan.
- **Ultrawide (≥ 2.0 aspect):** Unlocks side panels without stretching content — wider Home rail
  (U1), Library side preview pane (U2), compact content-sized Game Page achievements/sessions panel
  shown only when real data exists (U3), side-by-side Game Options + sub-sheet (U4), expanded
  Insights (U5), and Settings contextual help card (U6).
- **Artwork:** Home and Game Page heroes fetch 1080p landscape artwork (`t_1080p`, loaded as
  `bpart:<file>`, or `bpart2:<file>` for the copy of up to 2560×1440 on wide screens) with dark horizontal and vertical veils for contrast,
  and fall back to a clean ambient gradient instead of stretching portrait covers.
- **Motion:** The focus ring glides between controls of one layer (`BpMetrics.layer`), the cover rail slides under
  a ring that stays, drawers slide from the right edge, and a new hero fades in over the last one. See *Motion*.
- **Button names (`bp_glyph`):** A controller button is a light circle or pill. A key of the keyboard is a dark square cap
  with a line, so that the key `Y` does not look like the button Y. While letters go to a text, the names are those of
  the keys that work then (`Backspace`, `Space`, `PgUp`, `PgDn`), and a button without a key has no name.
- **Focus-driven scrolling:** Every scrollable drawer, list, and grid follows focus automatically
  with a subtle right-edge scroll indicator whenever content overflows.
- **Lists and layers:** Use `BpRows` and `BpGrid` for long lists: they draw only the rows near the focus, and
  `bp_wheel_moves` lets the wheel move the focus. The page and its state must use the same row heights and column
  counts. Draw each drawer and question with `bp_layer` or `bp_dialog`: they block the pointer and hold the keys.
- **Controller-only scope:** Window-only actions (open folder, open prefix, copy report) are omitted.
  "Close game" appears in the Quick Menu only for stoppable DRM-free games.
- **MangoHud screens (`bp_hud.blood`):** in Big Picture, **Settings → MangoHud** changes the default profile and **Game Options → MangoHud** opens the
  screen of one game. The left column is a 16:9 stage with the game artwork or ambient gradient, the scaled MangoHud preview, the live badge or mode
  caption, a status card for the store state, or three facts under the stage. The right column is the mode deck (Off, Default profile, Custom) for a
  game, or the source row for the default profile, followed by focus-scrolled sections: preset, metric toggles in groups, pickers for position, layout,
  size, background, FPS limit and toggle key, start hidden, and the store actions of the current state. On ultrawide a third card lists the overlay
  details and a summary of the profile. `A` changes the focused value, `B` goes back, `LT`/`RT` change the Settings topic; there is no tab strip.
