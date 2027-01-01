# The overlay on Windows: RTSS

On Windows, GameNode shows the performance overlay with [RivaTuner Statistics Server](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/)
(RTSS). RTSS draws the overlay and reads the sensors. GameNode writes a layout for it and sends it to RTSS. GameNode does not install or update RTSS. On Linux the
overlay is [MangoHud](proton.md#mangohud).

## What you need

- RTSS 7.3.7 or newer. *Settings > Overlay* says what is missing and opens the download page.
- One setup, which you confirm, and which asks for administrator permission.

## How to use it

1. *Settings > Overlay*: choose *Set up RTSS…* and confirm. Close all games first.
2. Choose what the default profile shows, its position and its look. The preview uses example values.
3. In the menu of an installed game, choose *Overlay…*, and then *Off*, *Default profile* or *Custom*. A game is *Off* until you change it. In a custom profile, *Copy from default* copies the default profile into it.

A change of the look or the mode applies without a Save button, also while the game runs. Only an FPS limit waits for *Apply*, which asks for permission.

## What GameNode changes in RTSS

The files of RTSS are in its folder under `Program Files (x86)`. GameNode keeps the former value of each one and gives it back when you remove the setup.

| File | Change |
|---|---|
| `Profiles\Config`, `[Plugins]` | The plugins `OverlayEditor.dll` and `HotkeyHandler.dll` are on |
| `Plugins\Client\OverlayEditor.cfg` | The layout is the file `rtss\gamenode.ovl` in the data folder of GameNode. Your layout is replaced in all programs, and is kept |
| `Plugins\Client\HotkeyHandler.cfg` | The first free slot loads that layout with **Ctrl+Shift+F12**. The game also gets this key |
| `Profiles\Global`, `[OSD]` | `EnableStat=0` ("Show own statistics" off): RTSS does not draw its own FPS number or benchmark line |
| `Profiles\gamenode.exe.cfg` | RTSS does not draw on the window of GameNode |
| `Profiles\Global` and `Profiles\<program>.exe.cfg` | The FPS limits that you apply |

RTSS reads these files when it starts, so the setup and the removal close RTSS and start it again. When Ctrl+Shift+F12 has another use in RTSS, or all four slots
are in use, nothing changes and GameNode says so.

## FPS limit

- The limit of the default profile is the global limit of RTSS. **It applies to every program that RTSS draws on**, also games that are *Off* and games outside
  GameNode. For a game without a limit, choose *Custom* and then *No limit*.
- A limit of one game is for its program name. Two games with the same program name share it. GameNode says so.
- A store game must run once before you can set its limit, because GameNode must see which program it starts.
- A game that changes from *Custom* keeps its limit. The window of the game offers *Use the default limit*.

## Sensors

RTSS reads the sensors with its own provider. CPU temperature and power use a driver of RTSS. When the computer gives no value for a metric, that line shows what
RTSS shows without one, and the other lines still work. The values were not yet checked on a computer with a real graphics card.

## Limits

- RTSS has one layout for the whole computer. While two games run, both show the profile of the game with an overlay that is in front. A game that is *Off*
  shows it too, as long as a game with an overlay runs.
- A game that runs **as administrator**, and that started outside GameNode, gets a change only after another window was in front. The window of the game says so.
- **Exclusive full screen** was not tested.
- A program that has its own RTSS profile with *Show own statistics* on still shows the statistics of RTSS.
- When you close GameNode, it sends an empty layout to RTSS. After a crash, RTSS keeps the last layout until GameNode starts again.

## Online games

Some online games do not accept a program that draws over them, and their anti-cheat can refuse to start with RTSS. Every game starts with the overlay *Off*.
Read the rules of the game before you turn it on.

## Removal

In the app: *Settings > Overlay*, *Remove from RTSS*. The layout, the settings and the FPS limits from before come back. A setting that you changed after the setup
stays as you made it. A profile that GameNode made for a game is deleted only while you have not saved it in RTSS; else only the limit goes.

**Before you uninstall GameNode, use *Remove from RTSS*.** The uninstaller does not change RTSS.

If GameNode is already gone, do it by hand in RTSS:

1. Open RTSS, choose *Setup*, then *Plugins*. In the settings of `HotkeyHandler`, clear the key that loads `gamenode.ovl`.
2. In `OverlayEditor`, load your own layout. If you did not use these two plugins before, turn them off.
3. In the global profile, turn *Show own statistics* on again if you want it, and set *Framerate limit* back to your value.
4. In the list of programs, delete the profile of `gamenode.exe` if you did not have it before; else set its *Application detection level* back.
   Then set the *Framerate limit* of each game that you limited.
