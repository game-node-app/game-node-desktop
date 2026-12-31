# GameNode Desktop design

Visual and interaction guidelines for GameNode Desktop.

- **Figma reference:** **Version 3.0** (`3994:677`) in the
  [GameNode Figma file](https://www.figma.com/design/ikcThguwowTdynGz0L2YkS/GameNode?node-id=3994-677),
  **Menus · Premium v2 (Sam)** (`4987:10202`) for settings and dialogs, and
  **Desktop · Tela grande** (`5356:677`) for Big Picture mode.
- **Tokens and primitives:** `packages/uikit` (`theme.blood`, `motion.blood`, `controls.blood`,
  `surfaces.blood`, `big_picture.blood`, `icons.json`).
- **Preview:** `scripts/gnb build gn.demo --dev` renders screens with sample data; `gn.uikit_gallery`
  shows the UI kit controls.

Treat this document as a shared visual baseline, not a rigid rulebook or an inventory of current screens.
When a new design needs another token, spacing step or reusable control, add it to `gn.uikit` and note
the guideline here.

---

## 1. Principles

1. **Native desktop with GameNode's look.** Figma frames reflect the web product; desktop borrows
   their visual language, not web-only features.
2. **Games carry the colour.** Covers, artwork and charts bring colour; chrome and surfaces stay dark,
   quiet and responsive to interaction.
3. **Input-native.** Desktop is keyboard-first (full keyboard navigation, context menus, multi-select,
   resizable panes). Big Picture is controller-first (10-foot legibility, clear focus ring).
4. **Clear hierarchy, comfortable density.** Most desktop copy is 12–14 px, led by one clear title or
   figure per surface. Panels sit edge to edge with crisp 1 px borders.
5. **Restrained accent.** Brand orange `#F15025` marks the primary action, active selection and focus.
   Semantic status and chart colours add meaning and are always paired with text or an icon.
6. **Dark-only and flat.** Surfaces are flat solid colours. Reserve gradients for functional jobs:
   legibility veils over artwork, missing-cover placeholders, avatars and ambient hero backdrops.
7. **Calm and non-blocking.** Background work (loading, scanning, syncing) reports inline or in chrome
   without freezing the window or shifting layout underneath the user.

---

## 2. Colour

All values are sRGB and defined in `packages/uikit/theme.blood`.

| Role | Value | Token | Typical use |
| --- | --- | --- | --- |
| Primary, accent | `#F15025` | `COLOR_PRIMARY` | Primary action, selection, focus |
| Primary hover | `#F3623B` | `COLOR_PRIMARY_HOVER` | Primary action hover |
| Tertiary | `#872C13` | `COLOR_TERTIARY` | Primary action pressed |
| Window background | `#161616` | `COLOR_BACKGROUND` | Main desktop content area |
| Canvas | `#0B0B0B` | `COLOR_CANVAS` | Big Picture base, modal bodies, dark inputs |
| Chrome | `#111111` | `COLOR_CHROME` | Top bar, sidebar, navigation rails, BP rows |
| Secondary | `#1A1A1A` | `COLOR_SECONDARY` | Detail panes, cards |
| Raised | `#222222` | `COLOR_RAISED` | Selected nav items, secondary buttons, raised tiles |
| Surface | `#262525` | `COLOR_SURFACE` | Hover fills, badges, empty covers, BP focused rows |
| Tooltip / Switch off | `#2E2E2E` | `COLOR_TOOLTIP`, `COLOR_SWITCH_TRACK_OFF` | Tooltips, inactive switch tracks |
| Borders (subtle → strong) | `#202020` – `#4A4A4A` | `COLOR_CHROME_BORDER`, `COLOR_BORDER_SUBTLE`, `COLOR_BORDER_OVERLAY`, `COLOR_BORDER_FLOATING`, `COLOR_BORDER_MENU`, `COLOR_BORDER_STRONG` | Dividers, cards, floating layers, interactive borders |
| Text (primary → muted) | `#FFFFFF` – `#7A7A7A` | `COLOR_TEXT_PRIMARY`, `COLOR_TEXT_DEFAULT`, `COLOR_TEXT_SECONDARY`, `COLOR_TEXT_DIMMED`, `COLOR_TEXT_MUTED` | Titles, body, descriptions, metadata, headers |
| Text on primary | `#EDEDED` | `COLOR_ON_PRIMARY` | Badges/counts over primary fill |
| Brand link | `#F15025` / `#F36742` | `COLOR_BRAND`, `COLOR_BRAND_4` | Text links, tile/row selection and focus |
| Success | `#3DD68C` | `COLOR_SUCCESS` | Connected, matched, running, saved |
| Warning | `#F5A524` | `COLOR_WARNING` | Ambiguous state, sync warning, unsaved draft |
| Danger | `#E5484D` | `COLOR_DANGER` | Destructive actions, errors |
| Scrollbar / Shade | `#FFFFFF` / `#000000` | `COLOR_SCROLLBAR`, `COLOR_SHADE` | Scroll thumbs and dark image veils |
| Chart hues | `#FFC857`, `#FF8A5C`, `#F2708A`, `#5B8DEF`, `#4CC9F0`, `#2DD4BF`, `#3DD68C`, `#8A9BB8` | `HUE_GOLD` … `HUE_SLATE` | Data visualisations (always labelled) |

- Use `subtle()`, `rgba()`, `over()`, `veil()`, `scrim()` and `faded()` from `theme.blood` for
  translucent fills so GPU blending matches sRGB expectations.
- Maintain WCAG contrast: pair status colours with icons or text, and use `COLOR_TEXT_DEFAULT`
  (rather than dimmed text) over `#262525` surfaces.

---

## 3. Typography

**Roboto** is bundled locally. Default line height is `1.4×` font size unless overridden.

| Role | Size & weight | Typical use |
| --- | --- | --- |
| Page lead | 20–28 px, semibold/bold | Page, game or period titles; hero figures |
| Section title | 18 px, semibold | Major card headings |
| Dialog / Modal title | 16–17 px, semibold | Modals, confirmations, empty states |
| Value | 15 px, semibold | Stat card figures |
| Body | 14 px, regular/semibold | Navigation, buttons, primary list rows |
| Description | 13 px, regular/semibold | Notices, menus, help copy |
| Small | 12 px | Metadata, counts, store names, field labels |
| Group header | 10–11 px, semibold, uppercase | Section labels (`LETTER_SPACING_LABEL` 0.8 px, `LETTER_SPACING_OVERLINE` 0.6 px) |

- Truncate single-line overflow with an ellipsis; avoid fixed box heights on text that can wrap.
- Use sentence case for titles and buttons; reserve uppercase with letter spacing for small group
  headers and overlines.

---

## 4. Spacing, radii and elevation

All dimensions are logical pixels scaled by the system DPI.

- **Spacing rhythm:** 8, 10, 12, 16, 20, 24, 32 px for layout; 2–6 px for tightly coupled parts
  (icon + label, title + subtitle).
- **Control heights:** 36 px standard buttons, 32 px compact/row/toolbar buttons, ~28 px icon buttons.
- **Separation:** 1 px borders separate adjacent panes; shadows distinguish floating layers.

| Radius | Token | Typical use |
| --- | --- | --- |
| 2–3 px | `RADIUS_XS`, `RADIUS_THUMB` | Tiny tags, row thumbnails |
| 4–5 px | `RADIUS_SM`, `RADIUS_SEGMENT` | Buttons, checkboxes, keycaps, segments |
| 6 px | `RADIUS_CONTROL` | Inputs, icon buttons, nav/menu items, tooltips |
| 8 px | `RADIUS_MD` | Cards, tiles, notices, menus, toasts |
| 10–12 px | `RADIUS_POPOVER`, `RADIUS_DIALOG` | Popovers, command palette, modals, dialogs |
| 16 px | `RADIUS_LG` | Large hero cards or feature callouts |

| Shadow (y, blur, alpha) | Token | Typical use |
| --- | --- | --- |
| 10, 28, 0.45 | `SHADOW_NOTIFICATION` | Toasts |
| 12, 32, 0.50 | `SHADOW_TOAST` | Menus, floating bars |
| 16, 40, 0.55 | `SHADOW_POPOVER` | Popovers |
| 20, 48, 0.55 | `SHADOW_DIALOG` | Modals, command palette |
| 24, 64, 0.60 | `SHADOW_ALERT` | Confirmation dialogs |

---

## 5. Desktop layout and surfaces

```
┌ Top bar · 48 px · drag area & background status ──────────────────────────────┐
├──────────────┬───────────────────────────────────────────┬────────────────────┤
│ Sidebar      │ Main content (Home, Library, Insights, …) │ Detail pane        │
│ (resizable)  │                                           │ (optional)         │
├──────────────┴───────────────────────────────────────────┴────────────────────┤
└ Status bar · 26 px · optional ────────────────────────────────────────────────┘
```

- **Responsive width:** On wide windows, add columns or side panels and cap readable column widths
  rather than stretching lines and cards indefinitely.
- **Reuse `gn.uikit` surfaces** so focus trapping, Escape handling and layering stay consistent:
  - `modal` for large focused tasks (settings, tools, saves, overlays).
  - `confirm` for short confirmations and destructive warnings.
  - `menu` / `popover` for contextual actions and pickers.
  - Toasts for non-blocking feedback (never steal focus; errors or ongoing work persist until resolved).
  - Inline `callout`, `banner`, `notice` and `empty_state` for persistent states and empty views.
- **Button hierarchy:** Primary for the single main action of a surface, Secondary for alternatives,
  Ghost for low-emphasis actions, Danger for destructive confirmations.
- **Availability:** If an action is temporarily unavailable for a reason the user can fix, keep it
  disabled with a nearby explanation; if it never applies to the item, omit it.
- **Administrator actions:** A button that makes Windows ask for permission has the shield icon. A choice that needs such
  permission stays a draft until its **Apply** button, so one request covers one decision.
- **Instant settings:** Toggle/choice settings apply immediately; free-form text edits offer explicit
  Save / Discard when dirty.

---

## 6. States and motion

| State | Treatment |
| --- | --- |
| Hover | One surface step lighter |
| Pressed | Primary darkens to `COLOR_TERTIARY`; other controls hold hover fill |
| Focus | Brand focus ring; inputs highlight their border |
| Selected | Subtle accent tint with brand border or text |
| Disabled | Reduced opacity with reason when not obvious |
| Busy | Inline spinner without shifting layout or blocking the window |
| Error | Danger ink near the field or in a toast, keeping surrounding UI usable |

**Motion guidelines** (tokens live in `packages/uikit/motion.blood`):

- Keep transitions brief, purposeful and interruptible—motion should clarify where focus or a layer
  came from, never delay input.
- Honour the **Reduce motion** preference across both Desktop and Big Picture.
- Avoid animating pointer-driven scrolling/resizing, and ensure resting screens draw zero idle frames.

---

## 7. Icons, brand, accessibility and content

- **Icons:** Tabler stroke icons in `packages/uikit/icons.json` (12 px in compact badges, 14–16 px in
  controls/navigation, 18 px in rows). Run `scripts/gnb icons` after edits.
- **Wordmark:** `packages/uikit/assets/gamenode-logo.svg` (keep its 72.8:28 aspect ratio and colours).
- **Accessibility:** Every control works from the keyboard, modals trap and restore focus, icon-only
  buttons carry accessible labels, and custom grids act as a single Tab stop with arrow navigation.
- **Languages & copy:** All UI copy lives in `packages/i18n/texts.json` (English and Brazilian
  Portuguese; run `scripts/gnb texts`). Account for 20–30 % longer Portuguese strings. Keep labels
  concise, add help text only when it clarifies a non-obvious consequence, display user/store names
  verbatim, and write actionable error messages rather than raw error codes.

---

## 8. Big Picture (Tela grande)

Big Picture is a fullscreen, 10-foot controller presentation of the app (`packages/uikit/big_picture.blood`).

- **Darker stage:** Base canvas `#0B0B0B`, drawers/rows `#111111`, raised tiles `#222222`, focused
  rows `#262525`, primary accent and focus ring `#F15025`.
- **Zero-shift focus ring:** A 4 px orange ring with a 4 px gap reserved in layout so moving focus
  never shifts neighbouring elements; covers do not scale on focus.
- **Responsive 10-foot scale:** Designed around a 1920×1080 base that scales cleanly to handhelds
  (1280×800), 4K TVs and ultrawide monitors (3440×1440), with independent text scaling and TV overscan
  safe margins.
- **Ultrawide (≥ 2.0 aspect):** Uses extra horizontal space for contextual side panels and details
  cards instead of stretching content.
- **Landscape artwork:** Heroes use high-resolution landscape artwork with dark legibility veils,
  falling back to a subtle ambient gradient rather than stretching portrait covers.
- **Distinct input glyphs:** Controller buttons appear as light circles/pills adapted to Xbox,
  PlayStation or Nintendo layouts; keyboard hints appear as dark square keycaps so letter keys are
  never confused with face buttons.
- **Long help:** A setting row holds one line of help. Longer words, and a warning that the user must read, go under the row.
- **Administrator actions:** Before Windows asks for permission, the app confirms and says that a mouse or a keyboard may be necessary.
- **Focus-driven navigation:** Scrollable lists, grids and drawers follow the focused item
  automatically, and desktop-only file/window actions are omitted from controller flows.

---

## 9. Figma reference map

File key `ikcThguwowTdynGz0L2YkS`. Use for visual treatment; desktop parts without a Figma frame do
not need one.

| Node | Name | Borrow | Ignore |
| --- | --- | --- | --- |
| `3994:677` | Version 3.0 page | Tokens, chrome, cards, buttons | — |
| `4945:752` / `4945:758` / `4945:728` | Variable collections | Core colour and spacing tokens | — |
| `4330:1986` | Top Bar | Height, chrome fill/border, wordmark | Web search/notifications |
| `4331:3200` | Button / Primary | Height, padding, label weight | — |
| `4330:3082` | Cards / Info Card | Padding, label-over-value pattern | — |
| `4330:1930` | Game Info · Overview | Detail layout, metadata cards, Play row | Web social/review tabs |
| `4117:3918` | Home | Cover rhythm, dark canvas | Web feed/trending/blog |
| `4987:10202` | Menus · Premium v2 (Sam) | Settings structure, switches, pills, kbd, toasts | Web premium/account content |
| `4856:3048` | Configurações (Sam) / Tokens | Raised, border and status tokens | — |
| `5356:677` (`6597:7605`–`6603:8182`) | Desktop · Tela grande (04–10) | Fullscreen layout, focus ring, glyphs, OSK, drawers, ultrawide | — |
