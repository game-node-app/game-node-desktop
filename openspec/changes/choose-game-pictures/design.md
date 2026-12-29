# Design

## Context

See proposal.md for the reasons and `specs/` for the behaviour. The present state:

- The default cover of a game is `<game id>.jpg` in the covers folder, from `t_cover_big` of IGDB (`FetchCover`,
  `packages/engine/work.blood`). `account_games` keeps its name.
- The default artwork is `art-<game id>.jpg`, from `t_screenshot_big` (`FetchArtwork`). `best_artwork` picks the largest
  wide one. The contract tells only `has_artwork`, and three places build the name from the game id again:
  `views/wanted.blood`, `views/detail.blood` and `views/home.blood`. `engine/recap.blood` does it too.
- An own cover exists only for DRM-free games: `Registration.custom_cover`, column `local_games.custom_cover`,
  files `local-<game>-<hash>.<kind>`. A picked file waits for Save (`picked_cover`, `DiscardCover`, `epochs`).
- `Machine.covers` (entry key to file) goes before the cover of the game in `row_of` and `row_of_indexed`.
- The UI keeps a picture by the name of its file. A new picture under an old name does not show.
- GameNode has what we need, without a session: `GET game/cover/{id}/options`, and `POST game/repository/{id}` with
  `relations.artworks`. The options already leave out the default cover.
- Of the games that were looked at on 2026-12-29, five had 1 to 7 cover options and 5 to 20 artworks. Hades has 19 artworks, 10
  of them with transparency: 4 of those are good pictures, the others are logos, icons and one that is empty as JPEG.

## Goals / Non-Goals

**Goals:** one rule for which picture shows; no request and no memory while the window is closed; no lost own cover.

**Non-Goals:** sharper pictures than today; a history of choices; sync.

## Screens

The pictures in [screens/](screens/) are the reference for the implementer. They are drawn at 1280×800 over real
screens of `gn.demo`, in Portuguese. `screens/screens.html` has all of them with their CSS. Where a picture and
`DESIGN.md` or `gn.uikit` disagree, the control of `gn.uikit` wins: do not draw a control again to match a pixel.

| Picture | Shows |
| --- | --- |
| [01](screens/01-entry-points.png) | The two ways in: the button over the artwork and the entry in the menu (the menu is shortened) |
| [02](screens/02-covers.png) | Covers, with one selected and one under the pointer |
| [03](screens/03-artworks.png) | Artworks, with a scroll bar |
| [04](screens/04-own-image-and-download.png) | An own picture in use, and an option that is fetched |
| [05](screens/05-loading.png) | The options load |
| [06](screens/06-no-match.png) | A game without a match |
| [07](screens/07-offline-and-errors.png) | Both callouts; usually only one shows |
| [08](screens/08-no-alternatives.png) | No other pictures, and a game without an artwork |
| [09](screens/09-game-settings.png) | The button in Game settings of a DRM-free game |
| [10](screens/10-tile-states.png) | Every state of a tile |

### Window

- `modal`, 880×640, at most the window less 16 px on each side. Title "Game pictures", subtitle "title · store". No
  footer: a choice applies at once, so there is nothing to save.
- Bar: padding 16/20/12. Left `segments` (Cover, Artwork); then one dimmed line of 12 px; right a Secondary `button` with
  the icon `Photo`. The line may wrap. When the bar is narrower than 640 px, the line goes below the bar.
- Body: padding 20. Callouts stand above the grid and scroll with it. The window keeps its own scroll position (`wheel` and `scrollbar`, as in the
  library) instead of `v.scroll`, because the loader and the arrow keys need to know what is in the view.

### Grid

- Gap 16. Columns = `floor((room + 16) / (least + 16))`, at least 2, where least is 150 for covers and 256 for artworks. The
  tiles share the room equally. At 880 px that gives 5 covers or 3 artworks in a line.
- Cover tile: 3:4, radius `RADIUS_MD`, 8 px below it one centred line of 12 px that ends with an ellipsis; the full
  text is its tooltip and its accessible name.
- Artwork tile: 16:9, without a line below. Only Default, "Your picture" and "Current choice" have a tag inside: bottom left, 8 px
  from the edges, 22 px high, `COLOR_SHADE` at 0.72, white semibold 12 px.
- Order: Default, "Your picture" when there is one, then the options.

| State | Look |
| --- | --- |
| Normal | 1 px `COLOR_BORDER_SUBTLE` |
| Pointer | 1 px `COLOR_BORDER_STRONG` |
| Keyboard focus | The brand ring of the kit with a gap of 2 px, so that it differs from the selection |
| Selected | 2 px `COLOR_BRAND`, a brand circle of 22 px with a check at the top right (8 px), semibold white text |
| Fetched after a click | Black veil 0.55 and a turning `Loader2` of 24 px. The former tile stays selected until the end |
| Small picture on its way | Flat `COLOR_SURFACE`, no motion |
| Small picture failed | The same with `Photo`, 24 px, `COLOR_TEXT_MUTED`. It can still be chosen |

Borders do not change the size of a tile. While the options load, nine flat tiles without names stand after Default (five for artworks); they take
no focus and are hidden from assistive technology. The grid is one stop for Tab, and arrow keys, Home and End move inside it. The bundled `ui`
package gets `View.skip_tab` for this. The scroll bars and the areas that take the wheel use it too: they were stops without a name in every window.

### Ways in

- Detail pane: `icon_button` of the kind Overlay, 28 px, icon `Photo`, left of the close button with 8 px between them, with a
  tooltip. It is always visible, not only under the pointer.
- `more_menu` and `game_menu`: "Change pictures…", icon `Photo`, right after the match entry. Not for several games.
- Game settings: the button "Change cover…" becomes "Change pictures…", and "Use the GameNode cover" goes away. The window opens over Game
  settings, and Escape closes only the window on top.

### Texts

| Key | English | Portuguese |
| --- | --- | --- |
| `pictures.open` | Change pictures… | Trocar imagens… |
| `pictures.title` | Game pictures | Imagens do jogo |
| `pictures.cover` / `pictures.artwork` | Cover / Artwork | Capa / Artwork |
| `pictures.coverNote` | Only on this computer. The cover on your GameNode profile does not change. | Só neste computador. A capa do seu perfil no GameNode não muda. |
| `pictures.artworkNote` | Only on this computer. | Só neste computador. |
| `pictures.pick` | Choose from computer… | Escolher do computador… |
| `pictures.default` / `pictures.own` | Default / Your picture | Padrão / Sua imagem |
| `pictures.current` | Current choice | Escolha atual |
| `pictures.kind.localized` | Localized | Localizada |
| `pictures.kind.edition` | Edition | Edição |
| `pictures.kind.alternative` | Alternative | Alternativa |
| `pictures.kind.historical` | Historical | Histórica |
| `pictures.artworkName` | Artwork {n} | Artwork {n} |
| `pictures.coverInstead` | The cover shows instead | A capa aparece no lugar |
| `pictures.noCovers` | This game has no other covers | Este jogo não possui outras capas |
| `pictures.noArtworks` | This game has no other artworks | Este jogo não possui outras artworks |
| `pictures.useOwn` | You can use a picture from your computer. | Você pode usar uma imagem do computador. |
| `pictures.noMatch` | This game is not matched on GameNode | Este jogo não está associado ao GameNode |
| `pictures.noMatchHelp` | Match it to see its covers and artworks. You can already use a picture from your computer. | Associe o jogo para ver as capas e as artworks dele. Você já pode usar uma imagem do computador. |
| `pictures.loadFailed` | The options could not be loaded | Não foi possível carregar as opções |
| `pictures.loadFailedHelp` | Check the connection. The default and pictures from your computer still work. | Verifique a conexão. A imagem padrão e as do computador continuam disponíveis. |
| `pictures.badFile` | This picture cannot be used | Esta imagem não pode ser usada |
| `pictures.badFileHelp` | Choose a PNG, JPEG or WebP file of at most 20 MB. | Escolha um arquivo PNG, JPG ou WebP de até 20 MB. |
| `pictures.fetchFailed` | The picture could not be downloaded. Try again. | Não foi possível baixar a imagem. Tente de novo. |

The buttons use the texts `Library::Match…` and `Detail::Try again`, which exist already. A failed file dialog keeps the text of `drmFree.coverPickFailed`.

## Decisions

### D1. A choice belongs to the game, or to the entry without a match

There are two owners. A choice for a matched entry is stored for its `game_id`; one for an entry without a match, for
its `entry_key`. A part (cover, artwork) is resolved alone:

1. the choice of the entry; 2. the choice of the matched game; 3. the default.

The entry goes first so that an own cover from before a match stays. Choosing for a matched entry stores the choice for
the game and deletes the choices of that part for **every** entry with this match; otherwise an old one would hide the
new one. "Default" deletes both.

Rejected: a row for each entry. The copies of a game would differ, and a copy that a later scan finds would show
another cover. Rejected: only the game id. An entry without a match has none.

### D2. Two tables, without an account

```sql
CREATE TABLE chosen_game_pictures (
    game_id INTEGER NOT NULL,
    kind TEXT NOT NULL CHECK (kind IN ('Cover', 'Artwork')),
    image_id TEXT,              -- the picture at IGDB; NULL for an own file
    file TEXT NOT NULL CHECK (file <> ''),
    PRIMARY KEY (game_id, kind)
) STRICT;
CREATE TABLE chosen_entry_pictures (
    entry_key TEXT NOT NULL,
    kind TEXT NOT NULL CHECK (kind IN ('Cover', 'Artwork')),
    image_id TEXT,
    file TEXT NOT NULL CHECK (file <> ''),
    PRIMARY KEY (entry_key, kind)
) STRICT;
```

A choice belongs to the computer, as own covers do today, so `Adopt` has nothing to do and a sign-in changes nothing. There
is no foreign key to `games`: a choice outlives a game that is not listed now. Rejected: one table with two owners that can be
NULL; it needs partial indexes.

New changes of the store: `ChosenPicture { owner, kind, picture }` and `NoChosenPicture { owner, kind }`.

### D3. Own covers of today move; the old column stays empty

The migration copies `local_games.custom_cover` to `chosen_entry_pictures` with the key `manual:<id>`, then sets the column to
NULL. The files keep their names. The column itself stays, unread, with a comment in the schema: many tables refer to `local_games`
with `ON DELETE CASCADE`, so building that table again would risk the saves record of a user for one empty column.

`Registration.custom_cover` leaves the contract. The `artwork.set` call of plugins stores a cover choice for the entry, so
the protocol does not change. Its limits stay too: a PNG or JPEG of at most 8 MB.

### D4. The name of a file says which picture it is

| File in the covers folder | Picture |
| --- | --- |
| `<game id>.jpg`, `art-<game id>.jpg` | Defaults, as today |
| `pick-<image id>.jpg`, `art-pick-<image id>.jpg` | Chosen from IGDB |
| `own-<16 hex of SHA-256>.<kind>`, `art-own-<…>.<kind>` | From the computer |
| `local-…` | Own covers of before |
| `options/<number of the opening>/<image id>.jpg` | Small pictures of the open window |

So a new choice always has a new name, and the memory of the UI needs no change. All artworks start with `art-`, which the
wall of the sign-in page already leaves out. That wall must also leave out `own-` and `local-`: an own picture may be private.

An image id is accepted only when it has 1 to 64 of `a-z`, `0-9` and `_`. The address is made from it and the fixed host; an
address from an answer is never used. That also makes it possible to fetch a missing file again.

Sizes: covers use `t_cover_big` for both the tile and the choice, so the chosen file is a copy and needs no second
request. Artworks use `t_screenshot_med` (about 40 KB) for the tile and `t_screenshot_big` for the choice.

### D5. The contract carries files, not switches

`has_artwork: bool` in `DetailView` and `HomeGame` becomes `artwork_file: Option<str>`. `wanted`, `detail`, `home` and the recap
card use that name for the key and the path. The engine alone knows the rule of D1.

`Snapshot.pictures: Option<PicturesView>` exists only while the window is open: the entry key, title and store name, whether there is a match,
an error, and for each part the default file, the own file, the options (`image_id`, kind, label, file, failed), what is chosen, what is
fetched now, and whether the options load or failed. Commands: `Pictures(PicturesInput)` with `Open(key)`, `Close`, `Show(kind)`, `Retry`, `Choose { kind,
choice }` with `choice` one of `Default`, `Own`, `Igdb(image_id)`, and `PickFile(kind)`. Which part shows is a matter of the
view; `Show` only tells the engine to fetch the small pictures of that part (D7). The error belongs to a part.

A stored IGDB choice that GameNode does not list any more shows after Default as "Current choice". While the options load, it does not show, because it can still be
one of them.

### D6. One number for each opening

`Open` takes the next number, and each job of the window carries it. An answer with another number is dropped, and its own file is deleted
if it wrote a final one that nothing uses. Each part also counts its choices: only the answer to the last choice applies.

The number begins with the clock, so that the folder of an opening never has files of an earlier run. When the match of the open entry changes, the
engine asks again with the next number and keeps the own file. When the entry leaves the library, the window closes. Without a connection the options
fail at once, and Retry always sends a request.

An answer applies the choice and writes it to the database in the same step of `Core.handle`. If the write fails, the present
way to report a failed save applies.

### D7. Small pictures

Both lists are asked for when the window opens, because the default of each part is needed as well. The small pictures of a part are
fetched only when that part first shows. They count as pictures in `gets_pictures`, so they never take the last free worker. At most
60 options of a part are shown. The view asks the loader only for the tiles on the screen and one line around them.

At most 6 small pictures are fetched at a time. `options/` is emptied at the start of the app and when the window closes. After it closes, the loader frees these pictures at once.
Its usual rule keeps up to 96 pictures for the way back, but the folder of an opening never comes back, and the measure of 6.3 showed 23 MB that stayed.

### D8. An own picture stays while the window is open

When the user goes from an own picture to another one, the file stays until `Close`, so that it can be compared and taken again. `Close`
deletes the files that no row uses. If the app ends before that, the next start deletes files that begin with `pick-`, `art-pick-`,
`own-` or `art-own-` and that no row names, but **only after the choices were read without an error**, and only
files that are older than this start. A `local-…` file is never deleted here.

### D9. Which artworks are offered

Wider than high and at least 800 px wide; those without transparency first, then by area. The website skips every artwork with
transparency, but the numbers in Context show that this loses good ones. Showing them last lets the user decide.

The rule for the default artwork does not change. The picture that this rule picks from the same answer is left out of the options,
because Default shows it. If the stored default file came from an older answer, the two can differ, and then the newer picture is not
offered. This needs a change of the catalogue for that game, so it is accepted.

### D10. A missing file

At the start a worker looks which files of the choices exist. For a missing one, the game shows the default and the row stays. If the row has an
`image_id`, the file is fetched again, in the lane of the covers, at most four each second. A try that fails comes again after ten minutes while
GameNode can be reached. This also covers a restored copy of the database, which holds no pictures.

## Risks / Trade-offs

- [Two accounts on one system user see the same choices] → Accepted. Own covers work so today.
- [An IGDB picture with transparency is empty or a logo] → It comes last, and the user sees it before the choice.
- [A large own artwork needs memory for its decoding] → At most 20 MB of file; `load_picture` scales it in a reader. Use the path of
  captures for own JPEG artworks if a 4K file shows a peak in the measure of task 6.3. Measured: about 63 MB for less
  than half a second on Linux, which is accepted for now.
- [Another branch takes the next number of a migration] → The number is given when the branch is merged; on this base it is 22.
- [`feat/proton-games` changes the same files of the store and the library] → Merge it first, or expect conflicts.

## Migration Plan

One migration, in both ways to the present shape: the list and `FRESH_SCHEMA`. An older version of the app does not open a newer database, as with
every migration. The daily copy of the database is the way back; own covers show again there, because their files are kept
as long as a row names them.
