# Design

## Context

Read [research.md](research.md) first. "Tested" there means a virtual machine with Windows 11, RTSS 7.3.7, Direct3D in software, UAC off, and no real game.

What exists: `gn.contract.HudProfile` and `HudView`, `engine/hud.blood` (state), `engine/hudwork.blood` (files and stores), `engine/hudfile.blood` (text of the file),
`store/hud.blood` (tables), the form in `views/hud.blood` and `views/bp_hud.blood`. On Windows all of it returns early on `c.setup.windows`.

## Goals / Non-Goals

**Goals:** the same profiles and screens as on Linux; one administrator request for the setup; no request for a change of the look; every change in RTSS can be undone; no sensor code in GameNode.

**Non-Goals:** the list "Out of scope" in proposal.md.

## Decisions

### D1. RTSS draws and reads the sensors; GameNode writes a layout

GameNode writes `<data>\rtss\gamenode.ovl` for the plugin OverlayEditor. The other way, our own text in the shared memory, needs no setup, but GameNode would have to read every sensor and send text
during the game. It is not used.

The text comes from a pure function beside `hud_text`, with a test for each metric. Sources: the table "Metrics of MangoHud in RTSS" in research.md. `PositionSticky` 0–8 gives the position, `BgndColor` the
background, and `LockUserSettings=1` the font and the size of GameNode. The file uses CRLF, and only ASCII.

`Wine` and `Battery` have no source, so the form does not show them on Windows. They stay in the profile. So do the text lines of MangoHud.

Every layout ends its first layer with a marker: an empty colour tag, `<C=xxxxxx><C>`, whose six digits change with the text. It shows nothing and it stays in the text that
OverlayEditor puts in the shared memory (D2). An empty layout is one layer with only the marker, without a background, because a layout without layers leaves no text to check.

A sensor without a value (no driver, other hardware) shows as RTSS gives it. The preview says that its values are examples.

### D2. A new layout reaches RTSS with a key

RTSS reads the file only on a load. The setup binds `Load <path>` to **Ctrl+Shift+F12** (`0003007B`) in HotkeyHandler. A worker writes the file with an atomic rename and then sends the key with `SendInput`, with scan codes.

- HotkeyHandler counts the modifiers that are down, and a sent release would also reach the game. So the worker does not send while Ctrl, Shift or Alt is down.
- Windows blocks a sent key while the window in front belongs to a process with higher rights, and `SendInput` still reports success. The worker does not send while such a window is in front.
- After a send, the worker reads the text of the slot `RTSSOverlayEditor` and looks for the marker. Without it, the load did not arrive. When the slot already has the marker, the worker sends no key.
- While a load waits or did not arrive, the worker tries again. It does this once each second, and only while a game with an overlay runs. A newer state replaces the old one.
- When the user chooses *Play*, GameNode loads the layout of that game before the game takes the front. So a game that asks for administrator rights gets it too. When the launch fails, the state of D3 returns.
- One job at a time, with the rest of 150 ms that `HUD_REST` already has. The last state wins.
- A key is sent only when RTSS runs, the setup is present, and the text is different from the last one that was loaded.
- The game also gets this key. The shortcut screen refuses Ctrl+Shift+F12 for the shortcuts of the user. While RTSS runs, Windows gives these keys to RTSS, so the screen does not see them and shows no message.

**Limit:** a game that runs as administrator, and that started outside GameNode, gets its layout only after another window was in front. The game window says it.
A scheduled task with administrator rights could send the key at any time. It was not chosen: it leaves a permanent elevated entry point for a rare case.

### D3. One layout for the computer

RTSS shows the same layout in every 3D program. So GameNode chooses one state:

1. The game with an overlay that is in front; without one, the game with an overlay that started last.
2. No such game: an empty layout.

*Off* gives the empty layout at once. When GameNode ends, it loads the empty layout first. After a crash, the last one stays until the next start of GameNode, which writes the right one.

### D4. Setup and removal by an elevated start of GameNode

The files of RTSS are in `Program Files (x86)`, and `RTSS.exe` itself asks for elevation. GameNode stays `asInvoker` and starts itself once with the verb `runas`:

```text
gamenode --rtss-setup LAYOUT SLOT
gamenode --rtss-remove LAYOUT SLOT FORMER... [PROGRAM|global FPS|default FORMER|none 1|0]...
gamenode --rtss-limit global FPS      gamenode --rtss-limit PROGRAM FPS|default
```

`SLOT` is the shortcut `OVM1` to `OVM4` that the main process chose from the same file. The elevated process chooses again, and stops when it gets another answer. A removal has one `FORMER` for each key below, in a fixed order
(`nofile`, `nosection`, `nokey`, or `v` and the bytes in hex), and then four values for each limit that GameNode set.

The second process opens no window and no database, does only this action, and answers with an exit code. The main one waits on a worker. A refused request is a normal answer, not a failure.

Rules for the elevated process, because its arguments come from a process without rights:

- It takes the RTSS folder only from `HKLM\SOFTWARE\WOW6432Node\Unwinder\RTSS`, never from an argument, and requires that `RTSS.exe` is there.
- `LAYOUT` must be an absolute path that ends with `\rtss\gamenode.ovl`, without control characters. With another administrator account the data folder of the user is not the one of the process, so the path must be an argument.
- `PROGRAM` is a file name that ends with `.exe`, without separators. `FPS` is 0 (no limit) or a value of `HUD_LIMITS`. A removal also accepts a former limit from 0 to 1000.
- It writes only the keys below, and leaves every other line of a file as it is.

| File | Setup | Removal |
|---|---|---|
| `Profiles\Config`, `[Plugins]` | `OverlayEditor.dll=1`, `HotkeyHandler.dll=1` | Former values |
| `OverlayEditor.cfg`, `[Settings]` | `Layout=LAYOUT` | Former value |
| `HotkeyHandler.cfg`, `[Settings]` | The first free slot of `OVM1` to `OVM4`: key, name, message `Load`, path | That slot empty, only if it still has our path |
| `Profiles\Global`, `[OSD]` | `EnableStat=0`: RTSS does not show its own FPS number or benchmark line (D7) | Former value |
| `Profiles\gamenode.exe.cfg` | `[Hooking]` `EnableHooking=0` (detection level 0), so that RTSS does not draw on GameNode | Former value; deleted, if GameNode made the file |

Every user can read these files. So the main process reads the former values **before** the request and saves them in the database; without that save there is no setup. A removal keeps a value that somebody changed after the setup.

Setup stops with a clear answer, and with nothing changed, when Ctrl+Shift+F12 already has another use in RTSS, or when all four slots are in use.

RTSS reads these files at its start, and writes `Profiles\Config` at its end. The elevated process closes RTSS, waits until the process ends, writes, and starts it again. It closes
RTSS with `WM_QUIT` to the thread of the window `RivaTunerStatisticsServer`; `WM_CLOSE` leaves the process running. When RTSS does not end in 15 s, nothing is written. GameNode refuses the setup and the removal while a game runs: a restart
takes the overlay away, and RTSS that starts during a Vulkan game can harm it.

### D5. The FPS limit

RTSS has two levels, and they are the two profiles of GameNode (tested, research.md row 7b):

| GameNode | RTSS |
|---|---|
| Default profile: No limit, or a value | `Profiles\Global`, `Limit` 0 or the value |
| Custom profile: **Same as default** | No key `Limit` in the profile of the program |
| Custom profile: **No limit** | `Limit=0` in the profile of the program |
| Custom profile: a value | `Limit` with that value in the profile of the program |

The elevated process uses the exports of `RTSSHooks64.dll`: `LoadProfile` (an empty name is the global profile), `SetProfileProperty("FramerateLimit")`, `SaveProfile`, `UpdateProfiles`. Then it **loads the profile again and
compares**, because these calls report success also when nothing was saved. "Same as default" takes the limit keys out of the file, then calls `UpdateProfiles`.

- The choice is a draft until *Apply*, with the shield of an administrator action. One request for each *Apply*.
- **The global limit is for every program that RTSS draws on**, also games that are *Off* and games outside GameNode. GameNode does not hide this: the control says it. It does not write a profile for each game that is *Off*,
  because that needs a request for each one. A game that must not have the limit uses *Custom* with *No limit*.
- A new custom profile changes no limit in RTSS, so a change of the mode needs no request. It shows "Same as default", or the limit that the program already has in RTSS.
- A custom limit needs the program, which is the one that GameNode saw as the process of this game. The name is that of a process of the game that RTSS draws on; without one, that of the process that started last,
  because a launcher starts first. Before the first run, a DRM-free game has its executable; a store game shows "Open the game once first".
- A limit needs the setup. When nothing was written in RTSS (a refused request, or a limit that RTSS did not keep), the database gets back what it had.
- RTSS knows only the file name. If another game of the library has the same name, the window says that both share the limit.
- A game that changes from *Custom* to another mode keeps its limit in RTSS. The window shows it and offers *Use the default limit*, with a request.
- Other values of a former profile of the user stay. The former limits, the global one too, are saved and come back on removal.

### D6. State of RTSS

A worker looks when a page or window opens, on *Check again*, and when a game with an overlay starts. No timer.

| State | Found by | Action |
|---|---|---|
| Not installed | No `InstallDir` with `RTSS.exe` | Open the page of Guru3D, Check again |
| Too old | `ProductVersion` of the RTSS registry key below 7.3.7 (the file version of `RTSS.exe` says 7.3.5) | The same |
| Key or slots in use | HotkeyHandler has another use | Check again |
| Not set up | A value of D4 is missing or different | **Set up RTSS** |
| Not running | No valid `RTSSSharedMemoryV2` (Windows drops it when RTSS ends) | "Start RTSS", which Windows confirms; not while a game runs |
| Ready | All of the above are good | Remove from RTSS |

`HudReach` belongs to the stores. Windows gets an enum of its own in the contract, and `HudView` says which overlay the computer has, so that the screens need no question about the system.

### D7. Average and 1% low

RTSS measures them only while the statistics of the process are on. When a game with *Lows* gets its layout, the worker sets `dwStatFlags = 1` in the entry of that process, with the offsets of the header and only for versions that it knows. It must not touch
`dwOSDX` and `dwOSDY`: 0 there means centered.

With the statistics on, RTSS also draws its benchmark line, and an empty layout leaves its own FPS number. Both go away with `EnableStat=0` (research.md rows 21 and 22), so the setup writes it in the global profile
(D4). A program with a profile of its own that has `EnableStat=1` still shows them; GameNode does not write the profile of each program.

### D8. Shortcuts

Show and hide: a keyboard and a controller combination, as on Linux. On Windows GameNode takes the keyboard combination itself with `RegisterHotKey`, only while a game with an overlay runs. It then loads the empty layout or the one of the game. It holds the
combination of the game that started last, and a press hides or shows every running game that has the same combination. The
controller uses the present `PadState`. A combination that another program has shows "In use by another program".

The shortcut for the FPS limit is not shown on Windows.

### D9. Storage

One migration, with the usual tests:

- `rtss_setup`: one row with the slot. `rtss_former`: one row for each key of D4, with what it had: no file, no section, no key, or its bytes (in hex, because
  they are in the code page of Windows).
- `rtss_limits`: program (empty for the global limit), limit or "Same as default", former limit or "was not there", and whether GameNode made the profile.
- `rtss_programs`: the program name of each game that ran (D5), so that its limit can be set while it does not run.

Profiles and modes use the present `hud_*` tables. A profile keeps the values that Windows does not show.

### D10. Screens

The present form, preview and window, with other texts and without these controls: more options as text, `MangoHud.conf`, activation in a store, limit shortcut, Wine and battery. Settings gets the topic **Overlay** where Linux has MangoHud, and the menu item is
"Overlay…". The callouts are the states of D6, first match wins. The callout of the setup says that Windows asks for permission. The setup confirms first and says what changes in RTSS and that the layout now in RTSS is replaced and kept; in Big Picture it also says the permission again, with the mouse or keyboard note. Each text is one short sentence or two, and a title that already says the state has no body.

Every start of the feature is off. The window tells that some online games do not accept a program that draws over them.

## Risks / Trade-offs

- **Exclusive full screen is not tested** → it needs a real GPU (task 1.4).
- **A game with administrator rights** in front blocks the key (tested) → D2 waits, checks the marker, and loads at *Play*; the window says the limit.
- **RTSS changes its format** → the check of D6 compares the values, and a missing one shows "Not set up". Nothing else breaks.
- **The user has a layout of their own** → it is replaced for all programs. The confirmation says it, and the removal gives it back.
- **The user removes GameNode without the removal** → RTSS keeps the last layout. The uninstaller cannot ask for rights in quiet mode; `docs/rtss.md` tells how to do it by hand.

## Open Questions

None. Group 1 answered them: RTSS closes with `WM_QUIT` (D4), and the marker in the shared memory shows that a load arrived (D2).
