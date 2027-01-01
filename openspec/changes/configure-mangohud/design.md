# Design

## Context

Today only `local_game_proton.mangohud` exists: it puts the `mangohud` wrapper in front of a DRM-free Windows game. The Steam plugin already edits a file of Steam
safely (`packages/plugin_steam/compat.blood`: surgical edit, copy, read back, `client_running`), and `compat.list`/`compat.set` are the pattern for a question that
changes a store. See proposal.md for the reason and the limits of this change.

Facts of MangoHud 0.8.4, from its source and a test on 2026-12-29:

- With `MANGOHUD_CONFIGFILE` it reads only that file. If the file is missing it shows its default overlay.
- It watches that file. Tested with `vkcube` in a headless gamescope: the limits 60 → 30 → 20 reached the running program, once by an atomic rename and once by a write
  in place, in about 0.5 s. **Not tested**: a real game, the container of Steam, and how the overlay looks.
- `MANGOHUD=1` alone turns on the Vulkan layer. That is enough for DXVK and VKD3D and does nothing when MangoHud is not installed. The `mangohud` wrapper also covers
  OpenGL, keeps the process id, and makes the start fail when it is not installed.
- `fps`, `frametime`, `frame_timing`, `gpu_stats` and `cpu_stats` are on unless the file has `=0`. The order of the rows is fixed (`legacy_layout`).

## Goals / Non-Goals

**Goals:** everything that a normal user changes in MangoHud is in GameNode; one activation per store game; no loss of the user's own text in a store; a small app in the tray.

**Non-Goals:** the list "Out of scope" in proposal.md; a full editor of all MangoHud options (the text field covers them); an exact preview.

## Screens

The pictures in `screens/` are the reference (1280×800, Portuguese). `screens/screens.html` has all of them in one page. When a picture and a control of `gn.uikit` differ, the
control wins. Fictional backgrounds come from `gn.demo`.

| Picture | Shows |
|---|---|
| `01-settings.png` | Settings > Overlay, top |
| `02-settings-scrolled.png` | The same page: performance, during the game, advanced |
| `03-game-activate.png` | The window of a game: Custom, activation missing |
| `04-game-live.png` | Activated, game running, model "Detailed" |
| `05-game-default.png` | Mode Default |
| `06-game-off.png` | Mode Off, change still in the store |
| `07-states.png` | Every callout and error |
| `08-entry-points.png` | Menu item, and the row in "On this PC" with its values |
| `09-game-settings.png` | The row that replaces the switch in Game settings > Proton |

### Entry points

- `game_menu` and `more_menu`: "Overlay…", icon `Cpu`, directly after "Game tools…" (where that item would be if it is not shown). Linux, one installed game.
- `on_this_pc`: a `fact` "MangoHud" as the last row. The value is a link that opens the window: `Off` (muted), `Default profile`, `Custom`, or `Not activated` (amber) when the
  mode is not Off, a store starts the game, and `in_store` is false.
- Game settings of a DRM-free game: a line with the state and the button "Configure…". It is in the part Proton for a Windows program (09), and in the part General for a
  native one. The window opens above Game settings, and Escape returns there. Unsaved fields of Game settings stay.

### The window of a game

`modal` 880×640, title "MangoHud", subtitle "<title> · <store>", no footer, because changes apply at once.

| Part | Measures and content |
|---|---|
| Mode bar | 56 high, padding 20 at the sides. `segments`: Off, Default profile, Custom. To its right, when the game runs with our overlay: a 6 px green dot and "The game is open. Changes show at once." |
| Strip | Only with a callout: below the bar, padding 0 20 14. One callout at a time, in the order of the table of states |
| Left | 538 wide, padding 20, gap 16, scrolls. Border above both columns |
| Right | 340 wide, padding 20, border at the left. It does not scroll. Preview 300×220, radius 8; below it "Preview with example values." |

If the modal is narrower than 760, the preview goes above the controls with a height of 160.

Left column by mode:

- **Off** (06): `EyeOff`, a title and one line. Below it the card "Launch options in <store>" with "Remove from <store>", only while `in_store` is true.
- **Default profile** (05): one card with "Edit profile…". It opens Settings > Overlay and closes this window.
- **Custom** (03, 04): the profile form.

### The profile form

One function draws it for the window and for Settings. Groups in this order, each a card with a caption as in Settings > Compatibility:

1. **What to show**: three `choice_chip`: FPS only, Basic, Detailed. None is selected when the metrics match no model. Below, `checkbox` items in two columns, 28 high, a child 24 to the right:

   | Group | Items (child items in brackets) | Option of MangoHud |
   |---|---|---|
   | Frames | FPS (Frame time) · Frame graph · Average and worst 1% | `fps` (`frametime`) · `frame_timing` · `fps_metrics=avg,0.01` |
   | Graphics card | Use (Temperature, Clock, Power) · Video memory | `gpu_stats` (`gpu_temp`, `gpu_core_clock`, `gpu_power`) · `vram` |
   | Processor | Use (Temperature, Power) · Use per core | `cpu_stats` (`cpu_temp`, `cpu_power`) · `core_load` |
   | System | RAM · Battery · Resolution · Time · Wine/Proton | `ram` · `battery` · `resolution` · `time` · `wine` |

   FPS only = `fps`. Basic = `fps`, `frametime`, `frame_timing`, `gpu_stats`, `cpu_stats`. Detailed = Basic, `fps_metrics`, `gpu_temp`, `gpu_core_clock`, `gpu_power`, `vram`, `cpu_temp`,
   `cpu_power`, `ram`.
2. **Appearance**: position, a 3×3 grid of 34×24 cells with a gap of 4 and an empty middle (one stop for Tab, arrows move, each cell has a name such as "Top left"); layout `segments` (Vertical,
   Horizontal = `horizontal`, Compact = `hud_compact`); size (Small 18, Medium 24, Large 32 = `font_size`); background (None, 25%, 50%, 75%, 100% = `background_alpha`).
3. **Performance**: FPS limit, `picker` 150 wide: No limit (0), 30, 40, 45, 60, 72, 90, 120, 144, 165, 240.
4. **During the game**: switch "Start hidden" (`no_display`); custom keyboard and controller shortcuts for "Show or hide" (`toggle_hud`, default keyboard `F10`, no controller default) and "Toggle FPS limit" (`toggle_fps_limit`, default keyboard `Control_L+F10`, no controller default), allowing combinations of up to 4 keys/buttons independently per device, with Clear per slot and a "Reset shortcuts" button.
5. **Advanced**, folded at first, open when there is text: `line_box`, 64 high at least. While its text differs, "Unsaved changes" with Discard and Save are below it, as for each text field of Settings.
6. **Copy from default** (custom game profile only): a card above Restore defaults with a button that replaces the game profile with the default profile, extra options included, disabled when the profile already equals the default.
7. **Restore defaults**: a card at the bottom of the form with a button that restores the entire profile (metrics, appearance, FPS limit, start hidden, shortcuts, and extra options) to `HudProfile {}`, disabled when already at defaults.

First default profile: Basic, top left, vertical, medium, 50%, no limit, `F10` (show/hide), `Control_L+F10` (FPS limit), no controller shortcuts, not hidden.

### Settings > Overlay

New topic in Library after Proton, icon `Cpu`, Linux only, found by the search of Settings. Title 22, description, then:

1. Callout, when MangoHud is not installed.
2. Card "Default profile": help "For games without a setting of their own. N games use it now." and a `picker` 220 wide: "From GameNode", "My MangoHud.conf". The second is disabled with "File not found" when
   there is no file.
3. Preview 664×190, flat `COLOR_SURFACE`, with its line below.
4. The profile form. With "My MangoHud.conf", 3 and 4 are not shown, and the help of the card names the file (07).

### Big Picture

In Big Picture, MangoHud is reached from **Settings > Overlay** for the default profile and from **Game Options > MangoHud** for one installed game; the Game Settings row of Proton opens the same game screen.

- The screen has no tabs. At the left is a 16:9 stage with the artwork of the game or the ambient gradient, the same example overlay as the preview, and a caption with the mode or "Live". Below it is the status card of the current store state, or three facts: position, layout and show or hide.
- At the right, a game shows a deck of three cards for Off, Default profile and Custom; Settings shows the source row of the default profile. Under it, focus-scrolled controls follow the order of the sections: preset, metric toggles with their colour dot and switch, position, layout, size, background, FPS limit, start hidden, keyboard and controller shortcut capture rows for show/hide and FPS limit, reset shortcuts, restore defaults (with confirmation), and the action rows of the current state (copy text, check again, activate or remove).
- The left column of the stage also takes the game artwork when loaded; all preview work is drawing only. A profile change sends the same `Hud` commands as the desktop window.
- On ultrawide a third card, "Overlay details", lists the example values of the profile and a summary of its position, layout, size, limit, shortcuts and start hidden.
- Controller: `Up`/`Down` move between the deck or source row and the controls; `Left`/`Right` and `A` change the focused value or mode; `X` clears a focused shortcut row; clicking a mode card picks it; `LT`/`RT` change the Settings topic; `B` goes back. Leaving Big Picture or the game screen closes the engine window.
- The default-profile screen uses the existing `hud.*` texts, with four layout texts in `bp.hud.*`: `bp.hud.ledger`, `bp.hud.live`, `bp.hud.mixed`, `bp.hud.preset`.

### Preview

Text and rectangles in `draw`, no image work. Rows in the order of MangoHud: Time, GPU, CPU, cores, VRAM, RAM, Battery, FPS, AVG and 1%, Wine, graph, Resolution. Example values are constants. Text sizes 9/12/15 for
small/medium/large; background is black with the chosen opacity; 8 from the edge. Label colours: GPU `#2E9762`, CPU `#2E97CB`, VRAM `#AD64C1`, RAM `#C26693`, FPS `#EB5B5B`, graph `#00FF00`; they are the colours of MangoHud, so
they are constants of the preview and not of the theme. In the window it is over the artwork of the game when that is already loaded, otherwise over the flat surface. An overlay that is larger than its preview scales down to fit, so that every selected metric stays visible. Off and "Start hidden" show
"Hidden" over a veil. Mode Default with the user's file shows "Uses your MangoHud.conf" and no values. For a screen reader the preview is one image named "Preview of MangoHud".

### States of the window

First match wins. Only the first four hide the controls; the segments stay but are disabled.

| State | Tone | Actions |
|---|---|---|
| Asking the store (after 300 ms) | neutral, `Loader2` | none; the controls work |
| `sandboxed`, also a Flatpak emulator | neutral | none, controls hidden |
| Store without support | neutral | none, controls hidden |
| A plugin starts the game | neutral | none, controls hidden |
| MangoHud not installed | warn | Check again; no activation |
| `conflict` | warn | Check again |
| `client_running` after a try | bad | Copy text, Try again |
| Failure (`unreadable`, timeout, other) | bad | Copy text, Try again |
| Mode not Off and `in_store` false | warn | Copy text, **Activate in <store>** (primary) |
| Activated, or a game that GameNode starts | no callout | |

"Copy text" is shown only for a store with `launch_options`. During an activation its button shows the spinner and is disabled. When it succeeds: toast "MangoHud is active in <store>. You can open it again."

## Texts

Keys of `texts.json`. `{}` is the store, unless noted. Reuse the existing keys for "Game tools…", Discard, Save, Unsaved changes, Not installed and Check again when they exist.

| Key | en | pt |
|---|---|---|
| `hud.menu` | Overlay… | Overlay… |
| `hud.title` | MangoHud | MangoHud |
| `hud.about` | Shows FPS and hardware use over the game. | Mostra FPS e uso de hardware sobre o jogo. |
| `hud.off` | Off | Desligado |
| `hud.default` | Default profile | Perfil padrão |
| `hud.custom` | Custom | Personalizado |
| `hud.missing` | Not activated | Falta ativar |
| `hud.configure` | Configure… | Configurar… |
| `hud.live` | The game is open. Changes show at once. | O jogo está aberto. As mudanças aparecem na hora. |
| `hud.preview` | Preview with example values. | Prévia com valores de exemplo. |
| `hud.previewName` | Preview of MangoHud | Prévia do MangoHud |
| `hud.hidden` | Hidden | Oculto |
| `hud.previewFile` | Uses your MangoHud.conf | Usa o seu MangoHud.conf |
| `hud.offTitle` | MangoHud is off for this game | MangoHud desligado neste jogo |
| `hud.offText` | Choose a profile above to show FPS and hardware use. | Escolha um perfil acima para mostrar FPS e uso de hardware. |
| `hud.inStore` | Launch options in {} | Opções de inicialização na loja {} |
| `hud.inStoreText` | The game still opens with MangoHud, which stays hidden. Close {} to remove it. | O jogo ainda abre com o MangoHud, que fica oculto. Feche {} para remover. |
| `hud.remove` | Remove from {} | Remover de {} |
| `hud.usesDefault` | Uses the default profile | Usa o perfil padrão |
| `hud.usesDefaultText` | Changes to the profile apply to all games that use it. | Mudanças no perfil valem para todos os jogos que o usam. |
| `hud.editDefault` | Edit profile… | Editar perfil… |
| `hud.asking` | Checking {}… | Verificando {}… |
| `hud.needTitle` | Activate it in {} | Falta ativar em {} |
| `hud.needText` | Close {} and activate. This is needed only once for this game. | Feche {} e ative. É preciso só uma vez neste jogo. |
| `hud.activate` | Activate in {} | Ativar em {} |
| `hud.copy` | Copy text | Copiar texto |
| `hud.openTitle` | {} is open | {} está em execução |
| `hud.openText` | Close {} completely, also in the tray, and try again. | Feche {} por completo, também na bandeja, e tente de novo. |
| `hud.retry` | Try again | Tentar de novo |
| `hud.conflictTitle` | {} already starts this game with MangoHud or gamescope | {} já inicia este jogo com MangoHud ou gamescope |
| `hud.conflictText` | To control it here, remove them from the settings of the game in {}. | Para controlar por aqui, remova-os das configurações do jogo em {}. |
| `hud.failTitle` | Could not change {} | Não foi possível mudar {} |
| `hud.failText` | Nothing was changed. | Nada foi alterado. |
| `hud.failCopy` | You can copy the text and paste it into the launch options of the game. | Você pode copiar o texto e colar nas opções de inicialização do jogo. |
| `hud.flatpakTitle` | Does not work with {} in a Flatpak yet | Ainda não funciona com {} em Flatpak |
| `hud.flatpakText` | The Flatpak cannot see MangoHud or the files of GameNode. | O Flatpak não vê o MangoHud nem os arquivos do GameNode. |
| `hud.unsupportedTitle` | {} does not let GameNode activate it | {} não permite ativar por aqui |
| `hud.unsupportedText` | The store's own program opens the game. | O jogo é aberto pelo programa da loja. |
| `hud.pluginTitle` | A plugin starts this game | Um plugin inicia este jogo |
| `hud.pluginText` | MangoHud is not applied while the plugin controls the start. | O MangoHud não é aplicado enquanto o plugin controlar o início. |
| `hud.notInstalled` | MangoHud is not installed | MangoHud não está instalado |
| `hud.notInstalledText` | Install the package mangohud of your distribution. | Instale o pacote mangohud da sua distribuição. |
| `hud.mayFail` ({} = number) | Games of stores that may not open until then: {}. | Jogos de lojas que podem não abrir até lá: {}. |
| `hud.active` | MangoHud is active in {}. You can open it again. | MangoHud ativado em {}. Você já pode abrir a loja de novo. |
| `hud.removed` | MangoHud was removed from {}. | MangoHud removido de {}. |
| `hud.defaultText` ({} = number) | For games without a setting of their own. Games that use it now: {}. | Para os jogos sem ajuste próprio. Jogos que usam agora: {}. |
| `hud.sourceOwn` | From GameNode | Do GameNode |
| `hud.sourceFile` | My MangoHud.conf | Meu MangoHud.conf |
| `hud.fileText` ({} = path) | Uses {}. Edit that file outside GameNode. | Usa {}. Edite esse arquivo fora do GameNode. |
| `hud.fileMissing` | File not found | Arquivo não encontrado |
| `hud.show` | What to show | O que mostrar |
| `hud.model.fps` / `.basic` / `.full` | FPS only / Basic / Detailed | Só FPS / Básico / Detalhado |
| `hud.group.frames` / `.gpu` / `.cpu` / `.system` | Frames / Graphics card / Processor / System | Quadros / Placa de vídeo / Processador / Sistema |
| `hud.m.fps` / `.frametime` / `.graph` / `.lows` | FPS / Frame time / Frame graph / Average and worst 1% | FPS / Tempo de quadro / Gráfico de quadros / Média e 1% piores |
| `hud.m.use` / `.temp` / `.clock` / `.power` / `.vram` / `.cores` | Use / Temperature / Clock / Power / Video memory / Use per core | Uso / Temperatura / Clock / Consumo / Memória de vídeo / Uso por núcleo |
| `hud.m.ram` / `.battery` / `.resolution` / `.time` / `.wine` | RAM / Battery / Resolution / Time / Wine/Proton | Memória RAM / Bateria / Resolução / Hora / Wine/Proton |
| `hud.look` | Appearance | Aparência |
| `hud.position` | Position | Posição |
| `hud.pos.tl` / `.tc` / `.tr` | Top left / Top center / Top right | Superior esquerdo / Superior centro / Superior direito |
| `hud.pos.ml` / `.mr` | Middle left / Middle right | Meio esquerdo / Meio direito |
| `hud.pos.bl` / `.bc` / `.br` | Bottom left / Bottom center / Bottom right | Inferior esquerdo / Inferior centro / Inferior direito |
| `hud.layout` | Layout | Formato |
| `hud.layout.v` / `.h` / `.c` | Vertical / Horizontal / Compact | Vertical / Horizontal / Compacto |
| `hud.size` | Size | Tamanho |
| `hud.size.s` / `.m` / `.l` | Small / Medium / Large | Pequeno / Médio / Grande |
| `hud.background`, `hud.background.none` | Background, None | Fundo, Sem |
| `hud.performance` | Performance | Desempenho |
| `hud.limit` | FPS limit | Limite de FPS |
| `hud.limitText` | The game does not go above this value, also while the overlay is hidden. | O jogo não passa deste valor, mesmo com o painel oculto. |
| `hud.noLimit` | No limit | Sem limite |
| `hud.during` | During the game | Durante o jogo |
| `hud.startHidden` | Start hidden | Começar oculto |
| `hud.startHiddenText` | The key below shows the overlay. | A tecla abaixo mostra o painel. |
| `hud.toggle` | Show or hide | Mostrar ou ocultar |
| `hud.toggleLimit` | Toggle FPS limit | Alternar limite de FPS |
| `hud.device.keyboard` / `.controller` | Keyboard / Controller | Teclado / Controle |
| `hud.key.none` / `.clear` / `.reset` | Not set / Clear / Reset shortcuts | Não definido / Limpar / Restaurar atalhos |
| `hud.advanced` | Advanced | Avançado |
| `hud.more` | More MangoHud options | Outras opções do MangoHud |
| `hud.moreLabel` | One option per line | Uma opção por linha |
| `hud.moreText` | These options win over the choices above. | Estas opções valem mais do que as escolhas acima. |
| `hud.badLine` ({} = line) | Line {} is not an option. Use name or name=value. | A linha {} não é uma opção. Use nome ou nome=valor. |
| `bp.hud.ledger` | Overlay details | Detalhes do painel |
| `bp.hud.live` | Live | Ao vivo |
| `bp.hud.mixed` | Mixed | Misto |
| `bp.hud.preset` | Preset | Predefinição |

The pictures say "na Steam"; the program says "em Steam", because the core does not know the gender of a store name. This table wins.

## Decisions

### D1. One file per game, and its path never changes

`<data>/mangohud/<first 16 hex digits of the SHA-256 of the entry key>.conf`. Each start names that file, so a store needs one change only and a running game sees new values. The file has the full profile, is written to a temporary
file in the same folder and renamed. Its first line is `# GameNode Desktop. Changes here are replaced.` A change of the default profile writes the files of all games in the mode Default in one job.
Alternatives: `MANGOHUD_CONFIG` with all values (no change during a game, a store change for each edit); one file for all games (no custom profile); symlinks to one default file (a changed link does not reach a running game).

The writer sets `=0` for `fps`, `frametime`, `frame_timing`, `gpu_stats` and `cpu_stats` when they are off, and always writes `position`, `font_size`, `background_alpha`, `fps_limit` and `toggle_hud`. The lines of the user come last, because the last value wins.

### D2. Off keeps the file while the store has the change or the game runs

The file then has only `no_display`, `fps_limit=0`, an empty `toggle_hud=` and the five `=0`. MangoHud 0.8.4 never fires an empty key list. Without this, Off would need a closed store, or MangoHud would show its default overlay because the file is
missing. The file is deleted only when the mode is Off and `in_store` is false, or when the entry leaves the library and `in_store` is false. A game that GameNode started with the overlay keeps the same hidden file until it ends.

### D3. The user's file is a symbolic link

With "My MangoHud.conf", the file of each Default game is a link to `$XDG_CONFIG_HOME/MangoHud/MangoHud.conf` (or `~/.config/...`). Edits of the user reach running games; the change between the two sources takes effect at the next start. Files per program in that
folder are not used. The writer must never write *through* the link: rename replaces the link itself. A test proves that the user's file is unchanged.

### D4. How a start gets the overlay

| Start | Variables | Wrapper |
|---|---|---|
| Windows program with Proton, by GameNode or by a store | `MANGOHUD=1`, `MANGOHUD_CONFIGFILE` | none |
| Native or unknown program, emulator | `MANGOHUD_CONFIGFILE` | `mangohud` |

For a start by GameNode, the wrapper is used only when `mangohud` is in `PATH` at that moment. Any start with mode Off gets nothing. The existing order of wrappers stays: GameMode outside, then MangoHud. If the user set a `MANGOHUD*` variable in the variables
of the game, that variable wins. The five places are `local_launch`, `.Launch` and `.LaunchProton` in the jobs, `emulated_launch` and `start_emulated`. `StartGame` of a store does not change.

### D5. Two generic questions for stores

```text
launch.get { id }                     -> { variables: [[name, value]…], wrapper: str, windows: bool | null }
launch.set { id, variables, wrapper } -> {}        both empty = remove
```

`launch_changes: true` in `provider` offers them; like `launch_options`, only plugins of the app may have it. The SDK answers `unsupported` by default. Limits: 16 variables, names `[A-Za-z_][A-Za-z0-9_]*`, values 1,000 characters, wrapper one word of `[A-Za-z0-9._-]`. The new codes are
`conflict` and `sandboxed`; `client_running`, `unreadable`, `not_found` and `unsupported` exist or follow the same table. Time limit as for `compat.set`.

The core compares the answer of `launch.get` with what D4 gives. Equal: `in_store` = true. Different (a new data folder, or the game is now native): the window offers activation again. The core asks when the window opens and after `launch.set`; never at a scan, so that no plugin
starts for it. `in_store` in the database is the last known value and serves the detail pane.
Alternative: a message `hud.set`. It would put MangoHud into the protocol and could not carry other variables later.

### D6. Steam

The part of GameNode is one run of words directly before `%command%`:

```text
<user> env GAMENODE_LAUNCH=1 MANGOHUD_CONFIGFILE="/path/x.conf" MANGOHUD=1 %command% <user>
<user> env GAMENODE_LAUNCH=1 MANGOHUD_CONFIGFILE="/path/x.conf" mangohud %command% <user>
```

- Key: `UserLocalConfigStore/Software/Valve/Steam/apps/<id>/LaunchOptions` in `userdata/<account>/config/localconfig.vdf`, for `recent_account`. Names of sections compare without case. Missing sections are created.
- Text without `%command%` holds arguments: write `<part>%command% <text>`. Empty text: `<part>%command%`. `%command%` twice, or our mark without the expected form: `conflict`.
- Remove: cut from `env GAMENODE_LAUNCH=1` to just before `%command%`. If only `%command%` remains, delete the key. The rest keeps each space.
- `conflict` when the user's part has the word `mangohud` (also with a path), a name that starts with `MANGOHUD`, or `gamescope`.
- Refuse a value with `"`, `\`, `$`, a backtick, `%` or a control character with `unsupported`. Escape `"` and `\` for VDF once.
- Reuse the steps of `compat_set`: Steam closed, copy next to the file as `localconfig.vdf.gamenode.bak`, edit only the span, parse the result and compare it with the expected tree, check again that Steam is closed and the file did not change, rename, keep the file mode. The limit of the file size must fit
  `localconfig.vdf`, which is much larger than `config.vdf`; refuse a larger one.
- `windows` comes from the execution facts that the plugin already reads.

The text to copy is this part with `%command%`, made from `launch_options` of the manifest; the core fills `{variables}` with the part. The mark is in it, so a pasted text is recognised. The window of the game tools also gives a text for the same field: it goes *before* ours, and D6 keeps it.

### D7. Heroic and Lutris

Both use the store's own MangoHud switch, so that the user sees it there, and one variable. The mark is a second variable, `GAMENODE_LAUNCH`, whose value lists what is ours, such as `MANGOHUD_CONFIGFILE,mangohud`. A `mangohud` wrapper and `MANGOHUD=1` both become the switch; `launch.get` gives them back in the form that
fits the kind of game. Another wrapper: `unsupported`. The switch on without our mark, for the game or globally, or gamescope on: `conflict`. The program must be closed, because both keep settings in memory and can write them again.

- **Heroic**: `GamesConfig/<app>.json`, object `<app>`: `showMangohud` and `enviromentOptions` (spelled so in Heroic). Read as a JSON value and keep unknown fields. If the game has no own list, start with a copy of the global list, because an own list hides it. When removal leaves a list equal to the global one, delete
  the field. A missing file is created as `{"<app>": {…}, "version": "v0", "explicit": true}`.
- **Lutris**: `games/<configpath>.yml`: `system: mangohud: true` and `system: env:`. Edit lines only: block style with spaces, `system` and `env` absent, empty (`{}`) or a block. Tabs, anchors, other flow style, a duplicate key, or a global `mangohud` in `system.yml` or the runner's file: refuse. Read the
  result again with the same reader before the rename.

A game id from the Flatpak folder answers `sandboxed`. For all three, copies go next to the file, and nothing of the file goes to the log.

### D8. Tables

Migrations 24–25 and the same shape in `FRESH_SCHEMA`:

```sql
hud_settings(id INTEGER PRIMARY KEY CHECK (id = 1), user_file INTEGER NOT NULL DEFAULT 0)
hud_profiles(owner TEXT PRIMARY KEY, position TEXT, layout TEXT, size INTEGER, background INTEGER, fps_limit INTEGER, start_hidden INTEGER)
hud_metrics(owner TEXT REFERENCES hud_profiles ON DELETE CASCADE, metric TEXT, PRIMARY KEY (owner, metric))
hud_lines(owner TEXT REFERENCES hud_profiles ON DELETE CASCADE, place INTEGER, line TEXT, PRIMARY KEY (owner, place))
hud_bindings(owner TEXT REFERENCES hud_profiles ON DELETE CASCADE, action TEXT CHECK (action IN ('ToggleHud','ToggleLimit')), device TEXT CHECK (device IN ('Keyboard','Controller')), place INTEGER, key TEXT CHECK (key <> ''), PRIMARY KEY (owner, action, device, place))
hud_games(entry_key TEXT PRIMARY KEY, mode TEXT CHECK (mode IN ('Off','Default','Custom')), in_store INTEGER NOT NULL DEFAULT 0)
```

All columns are `NOT NULL`, with `CHECK` for the closed lists. `owner` is `''` for the default and the entry key for a game. No row in `hud_games` is Off. No row `''` is the first default profile. Changes: `HudProfileSaved`, `HudGameSaved`, `HudGameForgotten`, `HudSourceSaved`. The entry key is used because a game of a store and
the same game DRM-free start in different ways. Rows of an entry that leaves the library stay while `in_store` is true.

`local_game_proton.mangohud = 1` becomes `hud_games('manual:' || game_id, 'Default')`, and `user_file` becomes 1 if there was one, because those games used the user's file until now. The old column is set to 0 and nothing reads it. Without the user's file D3 falls back to the profile of GameNode.

### D9. Contract and engine

New `packages/contract/hud.blood`:

```text
HudMode      Off | Default | Custom
HudReach     Direct | Asking | Ready | Missing | Running | Conflict | Failed | Sandboxed | Unsupported | Replaced
HudProfile   metrics, position, layout, size, background, fps_limit, toggle_keys, toggle_buttons, limit_keys, limit_buttons, start_hidden, lines
HudView      installed, default_profile, user_file, user_file_path, user_file_exists, default_count, may_fail, bad_line, editor: Option<HudEditor>, controller_active
HudEditor    key, title, store, mode, profile, reach, in_store, busy, live, can_copy, bad_line, artwork_file
HudInput     Open(key) | Close | SetMode(mode) | SetProfile(HudProfile) | SetDefault(HudProfile) | UseUserFile(bool) | Activate | Remove | CopyText | Check | PadState(u32)
```

The detail view and Game settings get `hud: Option<HudSummary>` (`mode`, `missing`). `HudView` is absent on Windows. State is in `packages/engine/hud.blood`, jobs in `hudwork.blood`. Rules:

- `SetProfile` changes the state and the snapshot at once. The file job waits 150 ms for more changes, and there is one writer; a later write always wins. The database follows the existing join of small writes.
- An answer of `launch.get` or `launch.set` has the key and an operation number. A late answer changes `in_store` of its game but not another open window.
- `SetMode` and the file come first; `Activate` sends `launch.set` only after the file exists.
- At the start of the app, a job looks at the files of games that are not Off or are `in_store`, writes missing ones and deletes files without a game. It does nothing after a failed read of the database.
- Look for `mangohud` in `PATH` in a worker, when Settings or the window opens and with "Check again".

`ProtonOptions.mangohud` and what only it used go away, with the text `drmFree.mangoHudHelp`.

### D10. In the core, not in a new plugin

The issue speaks of plugins. A plugin that proposes a start replaces it, cannot add variables, and does not know the starts of stores. The overlay touches the five starts of the core and the screens. Only the part that knows a store is in that store's plugin.

## Risks / Trade-offs

- [The container of Steam cannot read the file] → It normally shares the home folder. Task 1.1 tests this first with a real game. If it fails, move the folder to one that it shares, before other work.
- [Steam changes the format, or writes from memory] → Closed store, copy, comparison of the tree, `conflict` when in doubt, and the text to copy.
- [Only the newest account of Steam is changed] → The window reads the state of the current one, so another account shows "Not activated".
- [MangoHud is removed later] → Windows games still start (D4). Native games of a store do not; Settings counts them (`may_fail`).
- [GameNode is removed] → Store games show the default overlay of MangoHud, or go on with the last file. `docs/proton.md` tells how to remove the text by hand.
- [An online game does not accept an overlay] → GameNode turns nothing on by itself. The guide says so.
- [The preview differs from the game] → It says that the values are examples, and changes reach the running game.
- [Another MangoHud version has other options] → Unknown options only make a line in its log. Tested version: 0.8.4.

## Migration Plan

Migration 24 runs once, with the usual copy of the database. An older version of the app opens no newer database, as today. Going back is by that copy; the changes in stores stay and go on to work with the last files.

## Open Questions

None that stop the work. Task 1.1 decides if the folder of D1 stays.
