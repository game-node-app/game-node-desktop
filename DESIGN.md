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

---

## 1. Principles

1. **A native program with GameNode's look.** Figma screens show the web product (feeds, reviews,
   profiles, premium, social). Desktop takes their visual treatment only. A feature does not ship
   because it appears in a reference frame.
2. **The library comes first.** Covers and titles carry the colour. The UI around them stays dark,
   flat and quiet.
3. **Keyboard first.** Every action works from the keyboard, and the focus ring is always visible.
   Desktop idioms are expected: context menus, multi-select, resizable panes and remembered layout.
4. **Dense but readable.** The base size is 14 px. Panels sit edge to edge, separated by 1 px
   borders. Large padding is kept for modals and empty states.
5. **One accent.** Brand orange `#F15025` marks the primary action, the current selection and focus.
   Do not use it for decoration.
6. **Dark only.** There is no light theme, theme switcher or premium palette.
7. **Never block the UI thread.** Loading, scanning and syncing appear as inline status, never as a
   frozen window.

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
| Subtle border | `#2A2A2A` | `COLOR_BORDER_SUBTLE` | Dividers, card and input borders |
| Primary text | `#FFFFFF` | `COLOR_TEXT_PRIMARY` | Titles, primary button labels |
| Default text | `#D9D9D9` | `COLOR_TEXT_DEFAULT` | Body text and controls |
| Secondary text | `#ADADAD` | `COLOR_TEXT_SECONDARY` | Descriptions, ghost buttons |
| Dimmed text | `#808080` | `COLOR_TEXT_DIMMED` | Metadata, counts, placeholders |
| Muted text | `#7A7A7A` | `COLOR_TEXT_MUTED` | Group headers, switch knob that is off |
| Success | `#3DD68C` | `COLOR_SUCCESS` | Signed in, matched, running, saved |
| Warning | `#F5A524` | `COLOR_WARNING` | Ambiguous match, sync failure, unsaved changes |
| Danger | `#E5484D` | `COLOR_DANGER` | Destructive actions, errors |

- `subtle(colour)` gives the quiet tint of a status colour (`1F` alpha, about 12 %, the value in Figma).
- The GPU mixes colours in linear light, and Figma mixes encoded values. Use `rgba`, `over`, `veil` and
  `scrim` from the theme for transparent colours, so that the result looks as in Figma.
- Pair a status colour with an icon or text. Colour alone is never the only signal.
- The switch knob that is off is `#7A7A7A`, not the `#1D1D1D` of the source, which has a contrast of
  only 1.2:1 against its track. The minimum is 3:1 (WCAG 1.4.11).

---

## 3. Typography

**Roboto** is part of the program and never loads from the network. Text takes an `Ink` (size, weight,
colour). A line without a height of its own is 1.4 times its size.

| Style | Size, weight | Use |
| --- | --- | --- |
| Dialog title | 17, semibold | Questions (`confirm`) |
| Modal title | 16, semibold | Header of a modal, empty states |
| Value | 15, semibold | Figures in stat cards |
| Body | 14, regular or semibold | Navigation, buttons, rows |
| Description | 13, regular or semibold | Notices, menus, help text |
| Small | 12 | Store name, play time, counts, field labels |
| Group header | 10–11, semibold, upper case, spaced | "YOUR SPACE", labels of figures |

- Letter spacing is only for upper-case labels (`label_caps`).
- A line that does not fit ends with an ellipsis. Titles in tiles have two lines at most.

---

## 4. Spacing, radii and elevation

- The spacing steps are 8, 10, 12, 16, 20, 24 and 32 px. Use 2–6 px only inside a control.
- Radii: 4 px (`RADIUS_SM`) for buttons, 6 (`RADIUS_CONTROL`) for icon buttons and inputs, 8 (`RADIUS_MD`)
  for navigation items and tiles, 10 (`RADIUS_POPOVER`) for popovers, 12 (`RADIUS_DIALOG`) for dialogs.
- Control heights: 36 px, and 32 px in toolbars and rows. Icon buttons are 28 px.
- The UI is flat. Borders separate panels; only layers that float have a shadow (`SHADOW_*`).
- Sizes are logical pixels. The system scale applies to all of them.

---

## 5. Layout

```
┌ Top bar · 48 px · drag area ──────────────────────────────────────────────────┐
├──────────────┬───────────────────────────────────────────┬────────────────────┤
│ Sidebar      │ Notices                                   │▏Detail pane        │
│ 160–360 px   │ Toolbar: search, filters, view            │▏260–520 px         │
│ (72 closed)  ├───────────────────────────────────────────┤▏                   │
│              │ Library: grid or list                     │▏                   │
├──────────────┴───────────────────────────────────────────┴────────────────────┤
└ Status bar · 26 px · optional ────────────────────────────────────────────────┘
```

- **Top bar.** The program draws the title bar and its window buttons. The empty parts move the window.
- **Sidebar and detail pane.** The user can resize both; the engine keeps the widths in the layout.
- **Grid.** Tiles are 140, 172 or 216 px wide (small, medium, large), with a cover of 227, 270 or 329 px
  (about 10:16) and 16 px between them.
- **List.** Rows are 52 px high. The table scrolls sideways when the window is narrower than its columns.
- **Virtual rows.** The library, the catalog and long lists draw only the rows that the window shows.

---

## 6. Components

Use what `gn.uikit` has before you create something new.

| Need | Use |
| --- | --- |
| Large work area (settings, tools, saves) | `modal`: drag by the header, resize by the corner, 960×720 px by default and never larger than the window |
| Question or short warning | `confirm` |
| Menu, context menu | `menu` with `MenuItem` |
| Panel at a control | `popover` |
| Result of an action | A toast: bottom of the window, ends by itself, never takes focus |
| Condition that stays | `banner` in the page, `callout` in a dialog |
| Nothing to show | `notice` or `empty_state` with the next action |

- These layers already do focus, Escape and stacking. Escape closes only the top layer.
- **Buttons** (`button`): Primary for the one main action of a surface, Secondary for alternatives, Ghost for
  low emphasis, Danger only to confirm a destructive action. An `icon_button` always has a label.
- When an action is not available, keep the button visible and disabled, and give the reason near it.
- **Settings** apply at once, except text fields, which show "Unsaved changes" with Discard and Save.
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
| Busy | The control shows a turning mark; progress is inline, never over the whole window |
| Error | Danger text at the field or in a toast; the other content stays usable |

Motion is minimal. Do not animate layout, covers or scrolling.

---

## 8. Icons and brand

- **Icons** are Tabler paths in `packages/uikit/icons.json`; run `scripts/gnb icons` after a change.
  Sizes: 12 px in tiles, 14–16 px in buttons, menus and navigation, 18 px in row tiles.
- **Wordmark:** `packages/uikit/assets/gamenode-logo.svg` is the exact Figma export. Keep its 72.8:28 ratio and
  do not redraw or recolour it.

---

## 9. Accessibility

- Every action can be reached and used from the keyboard, with a visible focus ring. `Ctrl+,` opens settings.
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
- Show game titles, collection names and store data exactly as received.
- Use sentence case for buttons and titles. Upper case is for group headers only.
- Errors say what happened and what to do next. Do not show a raw error code as the main message.

---

## 11. Figma reference map

File key `ikcThguwowTdynGz0L2YkS`. Use these frames for visual treatment only.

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
