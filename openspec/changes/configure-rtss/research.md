# Research: an overlay on Windows with RTSS

Date: 2026-12-31. This is the input for [proposal.md](proposal.md). Nothing here is implemented.

Question: can GameNode offer on Windows, with RivaTuner Statistics Server (RTSS), what `configure-mangohud` offers on Linux?

**Answer: yes, with RTSS 7.3.7.** GameNode can write a layout file, RTSS reads the sensors and draws, and a change can reach a running game
without administrator rights. The FPS limit is the exception: it needs administrator rights.

## How each fact was found

- **Tested**: seen in the prototype of 2026-12-31 (see [Test setup](#test-setup)).
- **Source**: read in the SDK, the manual or the license that RTSS 7.3.7 installs.
- **Reported**: from another project or a forum, not checked here.

## How RTSS works

| Part | What it does |
|---|---|
| `RTSS.exe` | One instance for the computer. Its hook library goes into each 3D program and draws there |
| `OverlayEditor.dll` | Plugin of RTSS. Reads a layout (`.ovl`), polls the sensors and gives the text to RTSS. **Off after installation** |
| `HotkeyHandler.dll` | Plugin of RTSS. Global keys. **Off after installation** |
| `RTSSSharedMemoryV2` | Shared memory: frame statistics of each program, and 8 slots of text for clients |
| `RTSSHooks64.dll` | Exports for profiles and flags: `LoadProfile`, `SetProfileProperty`, `SaveProfile`, `UpdateProfiles`, `SetFlags`, `GetFlags` |

- Installation folder: `HKLM\SOFTWARE\WOW6432Node\Unwinder\RTSS`, values `InstallDir` and `InstallPath`. (Tested)
- The active layout is `Layout=` in `Plugins\Client\OverlayEditor.cfg`. It can be a full path outside the RTSS folder. (Tested)
- The enabled plugins are in `[Plugins]` of `Profiles\Config`. (Tested)
- These files are in `Program Files (x86)`. Users can read them, and only administrators can write them. (Tested: access lists)

## Results

| # | Question | Result |
|---|---|---|
| 1 | Does RTSS load a layout that we generate, from a folder of the user? | Yes |
| 2 | Does RTSS see a change of that file by itself? | **No.** The file is read once, on load |
| 3 | Can a running game get a new layout? | **Yes.** HotkeyHandler can bind a key to `Load <path>`. A program without administrator rights wrote the file and sent the key with `SendInput`; the overlay changed at once |
| 4 | Can a client write text in the shared memory without administrator rights? | Yes. `<FR>` and `<FT>` work there too |
| 5 | Positions | All nine, with the tags `<P0>` to `<P8>` or `PositionSticky=` in a layer (0 top left, 4 middle, 8 bottom right) |
| 6 | Background with opacity | Yes, `BgndColor=AARRGGBB` in a layer |
| 7 | FPS limit for one game | With administrator rights: yes, at once, and only for that `.exe` (30.1 FPS; the other program stayed at 64) |
| 7b | Global FPS limit (`LoadProfile("")`, file `Profiles\Global`) | With administrator rights: yes, at once. Global 40: a program without a profile ran at 39.8 FPS, and one with its own limit of 30 stayed at 30.1. An own limit of **0** means no limit (219 FPS). A profile without the key `Limit` follows the global one (20.1 FPS) |
| 8 | FPS limit without administrator rights | **No, and it fails silently**: `SetProfileProperty` returns success, but nothing is saved. Read the value back |
| 9 | Average, 1% and 0.1% low | Empty until the statistics of that program are on (`dwStatFlags = 1` in its entry). This worked without administrator rights |
| 10 | Show and hide | `SetFlags(0xFFFFFFFF, 1)` worked without administrator rights. It is global |
| 11 | Two games at the same time | Both show the same layout |
| 12 | GameNode's own window | RTSS draws on it too |

The key `Ctrl+Shift+F12` worked, from the keyboard and from `SendInput`. `Ctrl+Shift+F13` from `SendInput` did not, although the source has F13 to F15.
The cause is not known.

## With UAC on (second run, 2026-12-31)

RTSS with High integrity, the other programs with Medium. Details in [windows-verification.md](../../../docs/windows-verification.md).

| # | Question | Result |
|---|---|---|
| 13 | Sent key from Medium, normal window in front | Loads |
| 14 | Sent key, window of an administrator program in front | **Nothing happens**, and `SendInput` reports success. The physical key loads |
| 15 | Sent key while a modifier is held | Shift and Ctrl: loads. Alt: does not |
| 16 | Close RTSS without a forced end | `WM_QUIT` to the thread of the window `RivaTunerStatisticsServer`. `WM_CLOSE` leaves the process. RTSS writes `Profiles\Config` at its end, not the plugin files |
| 17 | `EnableHooking=0` in `Profiles\gamenode.exe.cfg` | RTSS draws nothing on that program |
| 18 | Proof that a load arrived | The slot `RTSSOverlayEditor` holds the text of the layout in `szOSDEx2`, also with no 3D program |
| 19 | Shared memory after RTSS ends | Gone, also while a game that had RTSS still runs |
| 20 | Version of RTSS 7.3.7 | `RTSS.exe` says file version 7.3.5.28314. `ProductVersion` of `HKLM\SOFTWARE\WOW6432Node\Unwinder\RTSS` says 7.3.7 |
| 21 | Statistics of a process on (`dwStatFlags=1`) | `<FRAVG>` and `<FR10L>` get values. With `EnableStat=1` ("Show own statistics", the value of the global profile) RTSS also draws its benchmark line |
| 22 | `EnableStat=0` in the profile | No benchmark line and no FPS number of RTSS; the values of `<FRAVG>` and `<FR10L>` stay |
| 23 | Layout of task 2.1 | Vertical, horizontal, compact and empty draw as intended in a Direct3D program |

## Metrics of MangoHud in RTSS

"HAL" is the internal sensor provider of OverlayEditor. OverlayEditor also reads HWiNFO, AIDA64, MSI Afterburner, LibreHardwareMonitor, PresentMon
and Windows performance counters. (Source)

| `HudMetric` | In a layout | State |
|---|---|---|
| Fps, Frametime | `<FR>`, `<FT>` | Tested |
| Graph | `<G=Frametime,…>` | Tested |
| Lows | `<FRAVG>`, `<FR10L>`, `<FR01L>` | Tested, needs result 9 |
| GpuUse, GpuTemp, GpuClock, GpuPower, Vram | HAL `GPU1 usage`, `GPU1 temperature`, `GPU1 clock`, `GPU1 power`, `GPU1 memory usage` | Loads; **no real value**, the test machine has no GPU |
| CpuUse | HAL `CPU usage` | Tested |
| CpuTemp, CpuPower | HAL `CPU temperature`, `CPU power` | 0 in the virtual machine; needs real hardware. HAL uses a driver of RTSS |
| Cores | HAL `CPU1 usage`, `CPU2 usage`, … | Tested for CPU1. The layout needs one source for each core |
| Ram | HAL `RAM usage` | Tested |
| Resolution, Time | `<RES>`, `<TIME=%H:%M:%S>` | Tested |
| Battery | No HAL sensor found | Open: performance counter, or our own text |
| Wine | — | Does not apply |

## Compared with MangoHud

| MangoHud today | With RTSS |
|---|---|
| Off, Default, Custom; models; preview; Big Picture | Can stay the same |
| One file for each game, watched by MangoHud | One active layout for the computer. GameNode must load the right one when a game starts and ends |
| Start through the store (`launch.set`) | Not needed: RTSS finds the process. No activation for each store |
| Position, size, background, layouts | Possible, but the picture is not identical |
| Start hidden, show and hide | Possible, global |
| FPS limit and its key | Limit: administrator rights, and for each `.exe` name. Two games with the same name share it. The on/off flag is global |
| Text with more options | No equivalent |
| "My MangoHud.conf" | "My `.ovl` layout" |
| Works when GameNode is closed | The last layout stays. The change for each game needs GameNode |

## Ways to build it

### A. Layout file and a reload key (recommended)

GameNode writes `gamenode.ovl` in its data folder and RTSS reads the sensors. For a change, GameNode writes the file and sends the reload key.

- For: all sensors of RTSS, no sensor code in GameNode, almost the same shape as `hudfile.blood`.
- Against: a one-time setup in RTSS (two plugins, the layout, the key), and one of the four overlay keys of the user. The setup in files needs
  administrator rights and a restart of RTSS. The user can also do it in the RTSS window.
- It replaces the active layout of the user. Keep the former value, and put it back on removal.

### B. Text in a slot of the shared memory

GameNode writes the text in its own slot.

- For: no setup, no change in the RTSS files, does not replace the layout of the user. Irori uses this way (Reported).
- Against: GameNode must read CPU, GPU, RAM and the rest, and must update the text during the game.
- `<FR>`, `<FT>`, `<FRAVG>`, `<RES>` and `<TIME>` need no sensor, so "FPS only" is cheap.

A and B can live together: B for FPS without setup, and A for the full profile.

### Not recommended

- A plugin of our own inside RTSS: needs administrator rights and native code in the RTSS process.
- Installing or managing RTSS: see the next section.

## Limits and risks

- **License.** The user installs RTSS. GameNode does not bundle RTSS or copy code of its SDK, so the distribution terms of `RTSS.lic` do not apply.
- **Lessons of Irori** (Reported, [issue 957](https://github.com/irori-app/irori/issues/957)). It installed its own RTSS, changed the registry and wrote profiles. This gave
  "Access is denied" and conflicts with the RTSS of the user. It now uses only an RTSS that the user installed and started.
- **Elevation** (Reported). RTSS must have at least the rights of the game. `SendInput` to a window with higher rights can also fail.
- **Anti-cheat** (Source: manual). Some online games refuse RTSS. Keep the feature off by default.
- **Other overlays** (Source: manual). The Steam overlay and others can conflict.
- **RTSS that starts during a game** (Reported, CapFrameX): it can make a running Vulkan game unstable. Do not start RTSS while a game runs.
- **Shared memory**: use the sizes and offsets of its header, and set and clear `dwBusy` around a write. Do not touch `dwOSDX` and `dwOSDY` by accident: 0 means centered.

## Decisions of the maintainer (2026-12-31)

- The user installs RTSS. GameNode does the setup, with an administrator request when it is necessary: for the setup, and for each change of the FPS limit.
- The reload key is `Ctrl+Shift+F12`.

The scope is in [proposal.md](proposal.md).

## Open questions

On a real Windows computer:

1. GPU and CPU sensors on NVIDIA, AMD and Intel.
2. The reload key in exclusive full screen.
3. Vulkan, OpenGL and Direct3D 9 games, and the Steam overlay.
4. The cost of the statistics flag, and whether each new process needs it again.

## Test setup

- Windows 11 in a virtual machine (WinBoat, QEMU/KVM), no GPU: Direct3D in software. **UAC is off in this machine**, so the tests without administrator rights
  used a restricted token (`runas /trustlevel:0x20000`). That token had no administrator group, but it kept the *High* integrity level. So the limits of
  Windows between integrity levels were **not** tested.
- RTSS 7.3.7 (build 28314) from the address in the winget manifest `Guru3D.RTSS`. SHA-256 and signature checked.
- Programs: a small Direct3D 11 window with continuous frames (two copies with different names), and `demo.exe` of this repository (Direct3D 12).
- No real game was used, and no performance was measured.

## Minimal layout

```ini
[Master]
Implementation=2
FontFace=Unispace
FontHeight=-9
FontWeight=400
ZoomRatio=2
[Settings]
Name=GameNode
RefreshPeriod=500
LockUserSettings=1
[General]
Sources=1
Tables=0
Layers=1
[Source0]
Name=CPU usage
Units=%
Provider=HAL
ID=CPU usage
[Layer0]
Name=panel
Text=<C=EB5B5B>FPS<C> <FR>\nCPU %CPU usage%
PositionSticky=8
ExtentX=-16
ExtentY=-2
FixedAlignment=1
BgndColor=80000000
TextColor=FFFFFF
```

The reload key in `Plugins\Client\HotkeyHandler.cfg` (`0003007B` is Ctrl+Shift+F12):

```ini
[Settings]
OVM1Hotkey=0003007B
OVM1Desc=GameNode
OVM1Message=Load
OVM1Params=<full path of the layout>
```

## Sources

- In the RTSS folder: `Doc\ReadMe.pdf`, `SDK\Include\RTSSSharedMemory.h`, `SDK\Plugins\Client\OverlayEditor`, `SDK\Plugins\Client\HotkeyHandler`, `SDK\Localization\Installer\RTSS.lic`
- [CapFrameX](https://github.com/CXWorld/CapFrameX), [rtss-cli](https://github.com/xanderfrangos/rtss-cli), [rtss-overlay-preset](https://github.com/SolidSnake1765/rtss-overlay-preset), [THE-RTSS-Overlay](https://github.com/BreadPitch/THE-RTSS-Overlay)
- [Guru3D forum: one overlay for different games](https://forums.guru3d.com/threads/customising-the-same-overlay-for-different-games.455838/)
