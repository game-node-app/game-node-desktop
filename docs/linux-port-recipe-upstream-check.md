# Upstream Linux instructions — backlog check

Every remaining guided Linux entry in `docs/linux-port-recipe-review.md` was matched to its
project repository through the release URL, and the default-branch README was fetched with
`raw.githubusercontent.com/<owner>/<repo>/HEAD/<name>` (82 of 82 found; `HEAD` resolves the
default branch). The snippets are what the READMEs say about Linux.


## Summary

- Entries checked: **82**
- Ready (Linux instructions found): **77**
- Need a look (no Linux section or a known gap): **5**
- READMEs mentioning SDL: **64** (build or runtime; the tar/AppImage may bundle it)
- READMEs with `chmod +x`: **3**
- READMEs naming a `.sh` file: **53**
- READMEs with no Linux section: **4**

## Findings that change the backlog

- **FINAL FANTASY XIII**: the x86-64 build is `WhiteRecompLauncher_linux` (architecture
  `unknown`, no extension); the ARM64 asset is the only one the filename rule recognizes today,
  so the app would pick it on x86_64. Needs task 2.13 (extension-less Linux asset ⇒ `bin`).
  The recipe slot is legitimate: the Steam game data folder is input.

- **The Elder Scrolls Adventures: Redguard**: the README says to pick the inner `Redguard`
  folder with `RGFX.EXE`, `maps` and `fxart` — exactly the slot. The Linux binary is `cyrus`;
  the release also publishes `cyrus-raytracing`, `cyrus-viewer` and `cyrus-with-mods` variants.
  Ready, with a note to name the launcher or pin the base variant.

- **Gothic 3: The Beginning** (resolved after this check): the README has no Linux heading, but it
  documents the portable app image `Gothic3/bin/Gothic3` and the JAR slot; the tarball extracts
  `Gothic3/` at its root. The backlog doc reflects the resolution.
- **FINAL FANTASY XIII** (resolved after this check): the x86-64 release file is
  `WhiteRecompLauncher_linux` with architecture `unknown` and no extension; tasks 2.13 (extension-less
  Linux asset) and 2.12 (host architecture) now select it and refuse the ARM64 asset on x86_64.
- **Release pages, not READMEs, document Linux for three of the checked entries.** Sonic Adventure 2
  names `SA2BLauncher`, Gunman's Proof lists its Linux build, and MX Unleashed documents
  `./openmx <iso>`. The README-only check missed them; the backlog doc records the resolution.
- **No Linux section** (asset exists, instructions are Windows-only): Gunman's Proof,
  Gothic 3: The Beginning, MX Unleashed, Sonic Adventure 2: Battle. Moved to “check”.

- **Launcher names**: most READMEs name the Linux binary or script while the catalog’s
  `preferredExecutables.linux` is empty. The overlay can name it (`launcher = { linux = "…" }`)
  to avoid a “choose the executable” stop after extraction. The `→` name below is what the
  README uses, when it can be extracted reliably.

- **SDL2**: 64 READMEs mention SDL. AppImages and some
  tarballs bundle it; a plain tarball may need the system library. This is a runtime note, not a
  recipe gate.


## Ready — Linux instructions found (77)

- **Ace Combat 6: Fires of Liberation** — `DogeXH/ACE6-Recomp-Linux-Binaries` — _SDL, tar.gz, .sh_
  - # Ace Combat 6 — precompiled Linux build Precompiled **Linux x86-64** AC6Recomp for Steam Deck and compatible PCs. Download the executable package from **[Releases](https://github.com/DogeXH/ACE6-Recomp-Linux-Binaries/releases)**; you do not need to compile th
- **Army Men: Sarge's Heroes** — `theurbanninja1993-sketch/army-men-sarges-heroes-recomp` → `army-men-sarges-heroes-recomp` — _SDL_
  - **Linux and Windows x64 releases available.** The Windows build was validated on Windows 11: level 1 through level 2, mouse and keyboard, and Classic and Modern controller modes. Steam Deck has not yet been validated separately. - **Windows: [v0.1.8-pal-previe
- **Banjo-Tooie** — `Vidanox/BanjoTooieRecompiled` → `run.sh` — _SDL, tar.gz, .sh, pkg_
  - load/unload, and save/load. Multi-minute soaks run without crashes, stalls, or missing-function lookups. That verification is on Windows x64; the Linux x64 build is newer — see [Known Limitations](#known-limitations). The one known visual limitation is describ
- **BattleTanx** — `wootbeer/btrecomp` → `BattleTanxRecompiled.exe` — _—_
  - ## Features - Runs natively on Windows and Linux, including the Steam Deck. - Widescreen. The HUD moves out to the edges of the screen. - High framerate. Set Framerate to Display in the graphics settings to match your monitor. stay in your user folder (`%LOCAL
- **BLiNX 2: Masters of Time & Space** — `apexJCL/blinx2-recomp` → `blinx2` — _tar.gz, .sh_
  - > | Mac (Apple silicon) | `blinx2-wizard-<version>-macos.zip` | > | Steam Deck or Linux PC | `blinx2-wizard-<version>-linux-x64.tar.gz` | <!-- /xbr:readme:download --> **No game is included.** You need your own copy of BLiNX 2; everything the | Windows 10 or 1
- **Bloodborne** — `droogie/bbhost` → `build` — _SDL_
  - bbhost is a translation layer that runs Bloodborne on Windows and Linux. The game's own 1.09 executable runs unmodified on the PC's x86-64 CPU; bbhost answers its calls into the PS4's system libraries with PC implementations, and recompiles its GPU work, GCN s
- **Bloodborne** — `kitocato/bloodborne-linux-arm64` → `bloodborne.sh` — _.sh_
  - # Bloodborne on Linux ARM64 (Bloodborne-Android port, desktop Linux build) An unofficial Linux aarch64 build of [ducvd89/Bloodborne-Android](https://github.com/ducvd89/Bloodborne-Android) 2.2.0 (commit `f241353`). That port runs the game's own code as native A
- **Body Harvest** — `danielgomesvieira2000/body-harvest-recomp` → `body-harvest-recomp.sh` — _.sh_
  - A native PC port of Body Harvest for Windows and Linux, made by statically recompiling the game with [N64Recomp](https://github.com/N64Recomp/N64Recomp). Unofficial, and not affiliated with the game's rights holders (DMA Design / Gremlin Interactive). Download
- **Call of Duty 2: Big Red One** — `SmokeDoggy044/CoD2-BRO-Native-Loader` → `build` — _—_
  - **Our own engine implementation of *Call of Duty 2: Big Red One*, built from source for Linux and Windows.** [![License: GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-blue)](LICENSE) ![Platforms: Linux | Windows](https://img.shield
- **Capcom vs. SNK 2** — `gibletto/cvs2-naomi-dc` → `build.bat` — _—_
  - The same C also runs elsewhere. `ports/` compiles it into PC, Linux, 3DS, PSP and MiSTer versions of the game, which play from your own disc. This is release 0.1: all three programs build byte for byte, and the ports play all three (the PSP the - PC (Windows) 
- **Conker's Bad Fur Day** — `sciaschi/CBFD-Recompiled` → `build.sh` — _SDL, .sh_
  - Ready-to-play Windows, Linux and macOS (Apple Silicon, macOS 15 or later) builds are on the [Releases page](https://github.com/sciaschi/CBFD-Recompiled/releases). Unpack one anywhere, run `ConkerRecomp`, and pick your US ROM in the launcher the first time. The
- **Conker's Bad Fur Day** — `DahSidiAbdallah/ConkerBFDReloaded` → `..` — _SDL, tar.gz, .sh_
  - Conker's Bad Fur Day: Reloaded is a native PC port of Conker's Bad Fur Day for Windows and Linux. The N64 game is **statically recompiled** with [N64: Recompiled](https://github.com/N64Recomp/N64Recomp) and drawn with [RT64](https://github.com/rt64/rt64), so i
- **Crash Bandicoot XS** — `NitorikoSkye/N-Larged-XS` → `..` — _SDL, tar.gz, .sh_
  - [Crash Bandicoot XS decompilation](https://github.com/Almamu/CrashBandicootXS-decomp). It isn't an emulator: it's the game's own code compiled for Windows, Linux and Android, with a modern front end on top. > **You need your own copy of the game.** This reposi
- **Crystal Defenders** — `Claudio5702/Cristalis` → `crystal_defenders.exe` — _SDL, tar.gz, .sh_
  - [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) and runs on a small runtime written for this one game. A Linux build is experimental. **No game assets are included**, in this repository or in the releases: the pictures, sounds, music and texts are read
- **DEEP** — `TheWWWorm/abyssal` → `python3 tools/engine_text.py check` — _tar.gz_
  - | Windows on ARM (ARM64) | `…-windows-arm64.zip` | `abyssal.exe` | | Linux x86-64 | `…-linux.tar.gz` | `AbyssalEngine/abyssal.x86_64` | | Linux ARM64 (AArch64) | `…-linux-arm64.tar.gz` | `AbyssalEngine/abyssal.arm64` | | macOS Apple Silicon | `…-macos.zip` | `
- **Donald Duck: Goin' Quackers** — `n64hub/donald-duck-goin-quackers-recomp` → `build/GoinQuackersRecompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build boots through the logos and the title, plays a new game through the newscast to the world map, and loads and draws every level of the game's table, the pause menu with them, with sound
- **Donkey Kong** — `gnome41/DK94-SGB` → `build-player` — _SDL, tar.gz, .sh_
  - on a small runtime (PPU, APU, timer, MBC1, Super Game Boy) on SDL2, for Linux and Windows. The ROM is **not** included. You need `Donkey Kong (World) (Rev 1) (SGB Enhanced).gb` folder (`launcher.ini` in SDL's pref path: `%APPDATA%\DK94\DK94-SGB` on Windows, `~
- **Dragon Quest IX: Sentinels of the Starry Skies** — `birabittoh/DQ9Recompiled` → `DQ9Recompiled` — _SDL, tar.gz_
  - | --- | --- | | Linux | `~/.local/share/DQ9Recompiled` | | Windows | `Documents\DQ9Recompiled` | | macOS | `~/Library/Application Support/DQ9Recompiled` | On first launch Windows asks whether to let the game through its firewall; allow it on private networks. 
- **Dragon Warrior IV** — `arichmondphoto/DragonWarrior4NESRecomp` → `build_macos.sh` — _SDL, AppImage, tar.gz, .sh_
  - I do not have access to a Windows machine, so this was authored and tested on what I have available (macOS on Apple Silicon and Linux x86_64). The Windows version is cross-compiled on Linux and checked with Wine. ## ROM (not included) Dragon Warrior IV (USA), 
- **Dyna Brothers** — `MatyMeatBoy/DynaBroCollection` → `DynaBrothers.exe` — _SDL_
  - - **Windows x64** — extract the ZIP and run `DynaBrothers.exe`. Place dumps in `roms/` or select them in the launcher. Keep the adjacent `data/` folder with the executable. - **Linux x64** — extract the archive and run `DynaBroCollection`. Requires glibc 2.36 
- **Eternal Darkness: Sanity's Requiem** — `griches/EternalDarknessRecomp` → `play.sh` — _tar.gz, .sh_
  - **Eternal Darkness: Sanity's Requiem** (GameCube, 2002) as a native game for the Mac, Windows and Linux / Steam Deck, built from **your own disc**. Nothing from the game is in this repository. The PlayStation 5 version is [PS5_EternalDarkness](https://github.c
- **Excitebike 64** — `n64hub/excitebike-64-recomp` → `build/Excitebike64Recompiled` — _SDL, .sh_
  - It plays in a browser too, at [n64hub.com/excitebike-64](https://n64hub.com/excitebike-64/) (`docs/web.md`), and the desktop builds for Windows and Linux are on the [Releases](https://github.com/n64hub/excitebike-64-recomp/releases) page. ## The ROM You need t
- **F-Zero X** — `n64hub/f-zero-x-recomp` → `FZeroXRecompiled.exe` — _SDL, tar.gz, .sh_
  - Releases for Windows (a zip: unzip it and run `FZeroXRecompiled.exe` from that folder) and Linux on x86-64 (a `.tar.gz`: extract it and run `FZeroXRecompiled` in that folder) are on the [Releases page](https://github.com/n64hub/f-zero-x-recomp/releases), witho
- **Final Fantasy V** — `brainWave4/FinalFantasyVSNESRecomp` → `build` — _.sh_
  - The platform built out depends on the OS you use for building. The project can build for Windows, Mac or Linux. For more details, go [here](docs/BUILDING.md).
- **Golgo 13** — `naparuba-retro/golgo13` → `roms` — _SDL, AppImage_
  - [![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE) ![platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux-lightgrey) ![language](https://img.shields.io/badge/C-11-informational) ![SDL3](https://img.shields.io/badge
- **Hybrid Heaven** — `ogdanimal/HybridHeaven-Recomp` → `..` — _SDL, tar.gz_
  - A native port of **Hybrid Heaven** (Konami, 1999) to **Windows, Linux and Android** — it plays the game natively on your PC, phone or handheld, with no emulator. The N64 code is statically recompiled with [N64: Recompiled](https://github.com/N64Recomp/N64Recom
- **James Bond 007: Nightfire** — `noodlecollie/nightfire-open` → `bond` — _SDL, .sh_
  - Nightfire Open is an open source reboot of [James Bond 007: Nightfire](https://en.wikipedia.org/wiki/James_Bond_007:_Nightfire) as a Half Life mod, which runs on Windows and Linux. ## Downloads * Run `bond.exe` on Windows * Run `bond` on Linux. ## Building The
- **Ken's Labyrinth** — `sacredbanana/lab3d-sdl` → `build-amiga.sh` — _SDL, .sh_
  - output, threading, and some graphics support functions. Music output is through Adlib emulation or MIDI (MIDI only on Windows, Linux and other operating systems with OSS-compatible sound APIs). This code is built for, and has been tested on, Windows 10, macOS 
- **Knuckles' Chaotix** — `YuutaTsubasa/ChaotixRecompiled` → `..` — _SDL, .sh_
  - | Windows | built and played (MSYS2 GCC, and MSVC) | | Linux | build configuration present, not yet run by the author | | macOS | [builds and runs](docs/BUILDING_APPLE.md) on Apple Silicon (an M1; every test passes, lockstep bit-identical) | | Android | [build
- **Lufia II: Rise of the Sinistrals** — `Cellenseres/Lufia2SNESRecomp` → `Lufia2Recomp` — _SDL_
  - ### Linux (including the Steam Deck) Requirements: CMake 3.24 or later, Python 3, GCC or Clang, and the SDL3 build dependencies. On Debian or Ubuntu: git submodule update --init --recursive cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release cmake --
- **Mario Golf** — `n64hub/mario-golf-recomp` → `build/MarioGolfRecompiled` — _SDL, .sh_
  - It plays in a browser too, at [n64hub.com/mario-golf](https://n64hub.com/mario-golf/) (`docs/web.md`), and the desktop builds for Windows and Linux are on the [Releases](https://github.com/n64hub/mario-golf-recomp/releases) page. ## The ROM You need that ROM a
- **Mario Kart Arcade GP 2** — `OpenGP-dev/OpenGP` — _SDL_
  - - The test suite (among others, differential tests that run the same guest code through the interpreter and the recompiled code) runs in CI on every push that changes the code, on Linux, Windows and macOS. - The hardware follows Dolphin's behaviour, and code p
- **Mario Party** — `n64hub/mario-party-recomp` → `MarioPartyRecompiled.exe` — _SDL, tar.gz, .sh_
  - Releases for Windows (a zip: unzip it and run `MarioPartyRecompiled.exe` from that folder) and Linux on x86-64 (a `.tar.gz`: extract it and run `MarioPartyRecompiled` in that folder) are on the [Releases page](https://github.com/n64hub/mario-party-recomp/relea
- **Mario Party 2** — `n64hub/mario-party-2-recomp` → `MarioParty2Recompiled.exe` — _SDL, tar.gz, .sh_
  - Releases for Windows (a zip: unzip it and run `MarioParty2Recompiled.exe` from that folder) and Linux on x86-64 (a `.tar.gz`: extract it and run `MarioParty2Recompiled` in that folder) are on the [Releases page](https://github.com/n64hub/mario-party-2-recomp/r
- **Mario Party 3** — `n64hub/mario-party-3-recomp` → `MarioParty3Recompiled.exe` — _SDL, tar.gz, .sh_
  - Releases for Windows (a zip: unzip it and run `MarioParty3Recompiled.exe` from that folder) and Linux on x86-64 (a `.tar.gz`: extract it and run `MarioParty3Recompiled` in that folder) are on the [Releases page](https://github.com/n64hub/mario-party-3-recomp/r
- **Midtown Madness 3** — `lakshya16157/midtown-madness-3-PC-Native` → `tools\car-mods\editor.cmd --game-dir "<install folder>\game_files"` — _SDL, tar.gz, .sh_
  - **The recompile is done.** Midtown Madness 3, the 2003 Xbox racing game, is recompiled into a native PC program: it runs as a real Windows and Linux game, not in an emulator. - **Native DirectX 11 and Vulkan.** Both renderers draw the game directly on your gra
- **Monster Hunter 4 Ultimate** — `CompaLarios18/MH4UltimateDC` → `build` — _—_
  - - A **static recompiler** translates the whole game (~40,000 functions, 3.2 M ARM/Thumb instructions) into C, generated on your machine from your own dump and verified against an ARM11 model ([`docs/RECOMPILER.md`](docs/RECOMPILER.md)). - That code runs as the
- **Monster Hunter Generations Ultimate** — `morerokk/MHGURecomp` → `mhgu` — _SDL, tar.gz_
  - <a href="https://github.com/morerokk/MHGURecomp/releases"><img src="https://img.shields.io/github/downloads/morerokk/MHGURecomp/total?style=flat-square&label=downloads&labelColor=1d1e22&color=c58a2e" alt="Downloads of all releases"></a> <a href="#requirements"
- **MOTHER 3** — `josiahg2502-glitch/Mother3Recomp` — _tar.gz_
  - MOTHER 3 for Windows, Linux and Android, built with gbarecomp and recomp-ui. Bring your own ROM and game files. ## Download | Windows x64 | 1.0.8 | [Windows ZIP](https://github.com/josiahg2502-glitch/Mother3Recomp/releases/download/v1.0.8/Mother3Recomp-v1.0.8-
- **NBA Hangtime** — `8bitninja64/HangtimeRecomp` → `hangtime` — _SDL, tar.gz_
  - A native PC port of NBA Hangtime (N64, USA) for Windows, Linux and Steam Deck, made by static recompilation. No emulator: the game's code is translated from your ROM and compiled on your PC. **Status:** fully playable from the title screen to the final results
- **NBA Jam Tournament Edition** — `PocketLucho/NBA-JAM---Recompiled` → `NBAJamRecomp` — _SDL, .sh_
  - Midway's NBA JAM arcade saga, **rebuilt from its original source code** and played in one Windows / Linux (SteamOS) application with a launcher and pause menu, CRT shaders, widescreen modes, online play, cheats and **static recompilation** of each game's TMS34
- **Need for Speed: Hot Pursuit 2** — `gabegm/nfshp2-recomp` → `nfshp2-launcher` — _SDL, tar.gz, .sh_
  - This setup supports a locally built **Linux x86_64** runner. It has been built and launched on Fedora/Aurora Linux. The RetroAchievements integration is compiled on Linux only. Steam Deck uses Linux, but this setup has not been verified on Steam Deck hardware.
- **NHL '94** — `1nputs/ninety-four` → `build` — _SDL, tar.gz, .sh_
  - EA's 4 Way Play, and rollback so no one waits on anyone's connection. Host from the menu, and the others join. Linux, Windows and Mac all play each other. - **Your favourite ROM hack's rosters, playable and editable.** Give it a hack made on the 32-team templa
- **ONScripter-EN** — `Galladite27/ONScripter-EN` — _SDL_
  - In the latter case, the recommended approach is to store game data somewhere appropriate (e.g. ```/usr/local/share/<title>```) and to create a shell script in an appropriate place (e.g. ```/usr/local/bin/<title>```) that launches the onscripter executable with
- **Paper Mario** — `n64hub/paper-mario-recomp` → `build/PaperMarioRecompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build boots through the logos and the intro story to the title, plays the attract demo with its battles, and plays a new game from file select into the world, with sound (the audio microcode
- **Parasite Eve** — `Blizz127/parasite-eve-decomp-port` → `parasite-eve-preview` — _SDL, tar.gz, .sh_
  - > [`native-only-d5efe5c0`](https://github.com/Blizz127/parasite-eve-decomp-port/releases/tag/native-only-d5efe5c0) > ships a Linux x86-64 archive and a Windows x64 archive. > Jump to [How to play](#how-to-play). ## About this project |---|---| | Linux x86-64 |
- **Perfect Dark** — `DabDavis/perfect-dark-dabs-mod` → `pd.x86_64` — _SDL_
  - **[Download](https://github.com/DabDavis/perfect-dark-dabs-mod/releases/latest)** — Windows, Linux and macOS. You supply the ROM; see [You need a ROM](#you-need-a-rom). There is also a [rolling dev build](https://github.com/DabDavis/perfect-dark-dabs-mod/relea
- **Power Drift** — `hojoworks/likethewind` → `LikeTheWind.AppImage` — _SDL, AppImage, tar.gz, chmod_
  - - Windows 10/11 x64, or x86_64 Linux with **glibc 2.34+** - X11 or Wayland on Linux - Your own MAME **`pdrift.zip`** World, Rev A - Windows 10/11 x64, or x86_64 Linux with **glibc 2.34+** - X11 or Wayland on Linux - Your own MAME **`pdrift.zip`** World, Rev A 
- **Prototype** — `openprototype-game/openprototype` — _.sh_
  - Linux and macOS: ``` curl -fsSL https://raw.githubusercontent.com/openprototype-game/openprototype/main/install.sh | sh
- **RalliSport Challenge 2** — `Mortify7612/RallisportChallenge2-decomp` → `..` — _SDL, .sh_
  - made by statically recompiling the original executable with the [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) toolkit. Linux first; the Windows build is cross-compiled and so far tested under Wine. **No game data is included.** You need your own copy o
- **Rayman 2: The Great Escape** — `n64hub/rayman-2-recomp` → `build/Rayman2Recompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build boots through the logos and the intro story, plays a new game into the Woods of Light, and loads and draws every level of the game's table, the pause menu and the world map's save prom
- **San Francisco Rush 2049** — `n64hub/rush-2049-recomp` → `build` — _SDL, tar.gz, .sh_
  - six race tracks race to the results screen, two- and four-player split screen renders, and Controller Pak saves survive a restart. There is a Linux build too, which boots and runs the title screen and first attract race with a software Vulkan driver (that driv
- **Serial Experiments Lain** — `Y0oshi/lain-psx-decompiled` → `lain` — _SDL, tar.gz, .sh_
  - <img src="https://img.shields.io/badge/language-C-555555?logo=c" alt="C"> <img src="https://img.shields.io/badge/platforms-Windows%20%7C%20macOS%20%7C%20Linux-6d6780" alt="Platforms"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" a
- **Sin and Punishment** — `wootbeer/snprecomp` → `SnPRecompiled.exe` — _SDL, tar.gz, .sh_
  - ## Features - Runs natively on Windows and Android. Linux and Steam Deck builds are untested. - Widescreen, with the HUD at the screen edges and the reticle reaching the full width (experimental). - High resolutions and framerates above 30 fps (experimental). 
- **Sonic Riders: Zero Gravity** — `KnivesDevilish/SR-Source` → `SR-Source` — _SDL, tar.gz, .sh_
  - <a href="#"> <img src="https://img.shields.io/badge/Platform-Linux%20%7C%20Windows-green" alt="Platform"> </a> <a href="#"> <img src="https://img.shields.io/badge/Recompiler-DolRecomp-orange" alt="Engine"> A modern static recompilation project for **Sonic Ride
- **Soulcalibur II** — `tmcleroy/soulcalibur2-recomp` — _SDL, .sh_
  - **An unofficial native port of Soulcalibur II (Xbox) for macOS, Linux (Steam Deck and Steam Machine included), Windows and Android.** It is a static recompilation of the Xbox game: its program is translated ahead of time into C and runs on a native runtime, wi
- **South Park: Let's Go Tower Defense Play!** — `superheher/south-park-tower-defence-recomp` — _—_
  - **Status: v1.0 (2026-06-10)** — fully playable natively on Linux/Vulkan (boot → menus → matches → saves, audio + input), mostly-60 fps gameplay; the heaviest wave peaks still dip (the v2 plan: `docs/ROADMAP-V2.md`). The distilled result is the granular fix ser
- **Spider-Man 2** — `SickSartori/sm2port` → `sm2.exe` — _SDL, tar.gz, .sh_
  - ### Linux (experimental, not tried yet) sm2port is a Windows program; like [mc3port](https://github.com/SickSartori/mc3port#linux-experimental), which uses the same runtime, it should run on Linux through **Wine**. **Nobody has tried this game there yet**: if 
- **StarCraft 64** — `n0madic/StarCraft64-recomp` → `make venv` — _SDL, AppImage, tar.gz_
  - | Android (arm64-v8a, Android 9 / API 28+) | Accepted on one physical phone and on emulators; wider device and performance testing has not been done | | Windows x86_64, Linux x86_64 (tar.gz, AppImage) | Cross-built (Windows menu and audio checked under Wine); 
- **Super Mario 64** — `n64hub/super-mario-64-recomp` → `SuperMario64Recompiled.exe` — _SDL, tar.gz, .sh_
  - Settings are saved as JSON in `%LOCALAPPDATA%\SuperMario64Recompiled\` (`~/.config/SuperMario64Recompiled/` on Linux), or in the working directory when it holds a `portable.txt`, so they can also be edited by hand while the game is closed. For the game exactly
- **Super Smash Bros.** — `n64hub/super-smash-bros-recomp` → `SmashBrosRecompiled` — _SDL, .sh_
  - Download the newest release for Windows or Linux from [Releases](https://github.com/n64hub/super-smash-bros-recomp/releases), unpack it and run `SmashBrosRecompiled` from its folder; the release's notes say what each needs. Pick the ROM with Load ROM, then Sta
- **Teenage Mutant Ninja Turtles** — `cheviman/tmnt-port` — _SDL, tar.gz_
  - Download the package for Windows, Linux or macOS from the [releases](https://github.com/cheviman/tmnt-port/releases) (on macOS TMNT Arcade comes in a package of its own, `tmnt-arcade-macos-universal.zip`; a Raspberry Pi 3 or later, with the 64-bit Raspberry Pi
- **The Elder Scrolls Adventures: Redguard** — `michidk/cyrus` → `cyrus.exe` — _—_
  - 1. Download the `cyrus` package for Windows, Linux or macOS from the [latest release](https://github.com/michidk/cyrus/releases/latest). 2. Extract the archive and start `cyrus.exe` on Windows or `cyrus` on Linux and macOS. 3. Choose the inner `Redguard` folde
- **The King of Fighters '98** — `danilopaulinodasilva/kof98recomp` → `setup.sh` — _SDL, tar.gz, .sh_
  - - **Play it and report problems**: what you did, what you expected, a screenshot or a `--record` clip. A scripted input file plus a frame number reproduces a run exactly. - **Test the build on Windows and Linux**, especially `Setup.cmd`. - **The launcher**: vi
- **The Legend of Zelda: Oracle of Seasons / Oracle of Ages** — `thibautbus/top` → `the-oracles-project` — _SDL, AppImage, tar.gz, chmod_
  - **Play Oracle of Ages and Oracle of Seasons in widescreen, on Windows, macOS, Linux and Android.** Your own ROM, untouched · Item hotkeys · Languages · RetroAchievements · Lua mods · Fan games - **Saves**: import a save from another emulator or from the Europe
- **The New Tetris** — `Tiptup300/TheNewT64risRecomp` → `..` — _SDL, tar.gz, .sh_
  - Grab the latest Linux build from the [Releases](../../releases) page, then: ```bash tar xzf TheNewTiptris-linux-x64.tar.gz cd TheNewTiptris ```bash tar xzf TheNewTiptris-linux-x64.tar.gz cd TheNewTiptris ./TheNewTiptris ``` sudo apt-get install -y cmake ninja-
- **The Simpsons Arcade** — `cheviman/simpsons-port` → `install.sh` — _SDL, tar.gz, .sh_
  - Konami's 1991 arcade game *The Simpsons*, for up to four players, as a game of its own on your computer (Windows, Linux, macOS, the Steam Deck), the Nintendo Switch, Android, iPhone and iPad, and Anbernic's handhelds. Not an emulator: the arcade's own program,
- **The Suffering** — `Anthonyp85/TheSuffering-Recomp` → `suffering` — _SDL, tar.gz, .sh_
  - # The Suffering — Unofficial Original Xbox to Native PC (Windows & Linux / Steam Deck) Static Recompilation > **Unofficial Clean-Room Project Disclaimer:** This is an **unofficial, independent, community-developed** static recompilation of the Original Xbox ve
- **Tony Hawk's Pro Skater** — `LANCommander/TonyWasAProSkater` — _SDL, tar.gz_
  - # Tony Hawk's Pro Skater for Windows and Linux A native Windows and Linux port of **Tony Hawk's Pro Skater** (PlayStation, USA, `SLUS_008.60`), built from a matching decompilation of the game's code. The game runs as a 32-bit program with an A native Windows a
- **True Crime: New York City** — `roz1077/true-crime-new-york-city-recomp` → `..` — _SDL, tar.gz, .sh_
  - <p align="center"> <strong>A native Windows and Linux recompilation port of the original Xbox game, with modern graphics and input options.</strong> </p> <p align="center"> <a href="../../releases/tag/v0.9.2-beta.5.1"><img alt="Beta 5.1 release" src="https://i
- **Turok 2: Seeds of Evil** — `n64hub/turok-2-recomp` → `build/Turok2Recompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build plays from boot through the menus and the opening scenes into the first level, the Port of Adia, with sound, and keyboard, mouse and gamepad input, and up to four players each on a pad
- **Turok 3: Shadow of Oblivion** — `n64hub/turok-3-recomp` → `build/Turok3Recompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build plays from boot through the menus, the character choice and the opening scene into the first level, the Breach, with sound, and keyboard, mouse and gamepad input. The game hasn't been 
- **Turok: Dinosaur Hunter** — `n64hub/turok-recomp` → `build/TurokRecompiled` — _SDL, .sh_
  - **Status:** released for Windows and Linux (`releases/`). The desktop build plays from boot through the intro and the title menu into the first level, with sound, and keyboard, mouse and gamepad input. The game hasn't been played past the first level's start y
- **Turok: Rage Wars** — `wootbeer/PaxDino` → `PaxDino.exe` — _AppImage_
  - ## Features - Runs natively on Windows. Linux and Steam Deck builds are experimental. - Widescreen. - High resolutions and framerates. - Bloom, anti-aliasing, and more. New installs are portable: settings, saves and the ROM are kept in the game's own folder (a
- **Wave Race 64** — `danielgomesvieira2000/wave-race-64-recomp` → `..` — _SDL, .sh_
  - A native PC port of Wave Race 64 for Windows, Linux and macOS, made by statically recompiling the game with [N64Recomp](https://github.com/N64Recomp/N64Recomp). Unofficial, and not affiliated with Nintendo. **Linux and macOS** ```sh git clone --recurse-submodu
- **Yoshi's Story** — `wootbeer/dinotale` → `DinoTale.exe` — _tar.gz_
  - [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) and is rendered with [RT64](https://github.com/rt64/rt64). For Windows and Linux, including the Steam Deck. Unofficial, and not affiliated with the rights holders. **No game files are - Runs nat
- **Zoids Saga** — `serivt/re-zoids-saga` → `re-zoids-saga` — _SDL, .sh_
  - The game is *re*implemented, hence the *Re:* in its name, as a native, cross-platform application (Windows, macOS, Linux, Android and web browsers) with a modern localization layer (Japanese, English, Spanish), while preserving the original gameplay behavior. 

## Check — no Linux section or a known gap (5)

- **FINAL FANTASY XIII** — `ps4star/WhiteRecomp` → `WhiteRecomp` — _SDL, AppImage, chmod, pkg_
  - Extremely optimized re-compilation of FF13 currently targeting x64 Windows, x64/ARM64 Linux, macOS, and Android. WhiteRecomp builds a native port of **FINAL FANTASY XIII** on your own computer. It uses your own Steam version of the game to do this. | Windows (
- **Gothic 3: The Beginning** — `spartalos/gothic3-beginning-pc` → `gradlew` — _.sh, no-linux_
- **Gunman's Proof** — `NineKain/ganpururecomp` → `build` — _SDL, .sh, no-linux_
- **MX Unleashed** — `FIZL0/openmx` → `kit` — _.sh, no-linux_
- **Sonic Adventure 2: Battle** — `sonsegajp/Sonic-Adventure-2-Battle-Recompiled` — _SDL, no-linux_
