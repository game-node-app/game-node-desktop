# Linux port edition notes — 2026-11-29

A sweep of the Linux catalog entries whose upstream recipe lists no setup slot. The
detail pane used to say such a port needed nothing from the player, but many projects
ship only a launcher, engine or recompiler and require the player's own game media.
Each confirmed entry carries an `edition` note in `ports/overlay.toml`; this document
records the evidence.

The exact notes are also kept in `scripts/data/edition-notes.json`. If an overlay refresh or a bad
merge drops them, restore them without scraping again with
`python3 scripts/restore-overlay-edition-notes.py`. The fallback release table has its own
generator, `scripts/scrape-fallback-releases.py`.

## Summary

| Result | Entries |
| --- | ---: |
| Linux entries with no setup slot (after the overlay) | 1011 |
| Marked with an `edition` note | 546 |
| README states no requirement | 450 |
| README unavailable | 15 |

## Method

Each entry's Quiver project repository was read at `HEAD` (README.md, readme.md,
README.MD, README.rst, README.txt, README). A sentence was accepted only when it
named game media (ROM/ISO/disc/dump/cartridge/package/game files/game data/assets/
BIOS), carried a supply or absence signal ("your own", "bring your own", "must own",
"not included", "no game files", "ships no"), and did not read as a build or
contribution instruction (compiler, cargo, tests, pull request). The entry's console
picks the note wording. Entries without such a sentence stay unmarked: the README not
saying it is not evidence that nothing is needed, and the generic detail-pane sentence
now covers them.

## Marked entries (546)

| Entry | Note kind | Repository | README evidence |
| --- | --- | --- | --- |
| 'Splosion Man | Xbox 360 game dump | `thefixinhixon/SplosionManRecomp` | No game data is included in this repository or its releases. |
| 13 Sentinels: Aegis Rim | game package (PKG) | `saulob/13-sentinels-aegis-rim-pc` | No game files included : bring your own legally obtained, supported 13 Sentinels: Aegis Rim PS4 package. |
| 3 on 3 NHL Arcade | Xbox 360 game dump | `startupandhold/3on3ArcadeRecomp` | No game content is included. |
| 3D Classics: Excitebike | ROM dump | `nvd123-YT/3DSClassicsRecompiled` | No game ROMs, copyrighted game assets, or generated title-specific game code are distributed. |
| 3D Dot Game Heroes | disc image (ISO/CHD) | `irnutsmurt/Cubic.Heroes` | - Your own disc of 3D Dot Game Heroes : US, BLUS-30490 , version 01.00. |
| Ace Combat 5: The Unsung War | disc image (ISO/CHD) | `Harold0777/eagle_five_recomp` | no game data and requires your own legally dumped copy. |
| Ace Combat 6: Fires of Liberation | Xbox 360 game dump | `Dipshet/GracemeriaRecomp` | 1) Make a disc image ( .iso ) of your own legally owned copy of the game. |
| Action Man: Operation Extreme | disc image (ISO/CHD) | `GnomeChimpsky/ActionManRecomp` | always read from your own disc image (see DISC.md). |
| ActRaiser | ROM dump | `DerrickGold/ar-recomp` | The game you build contains data from your ROM and is for your own use. |
| Aidyn Chronicles: The First Mage | ROM dump | `Aquatakat/hbht` | You must bring your own copy of the US 1.0 ROM. |
| Alien Resurrection | disc image (ISO/CHD) | `DiegoDeDios/AlienReRecomp` | all related game content belong to their owners; no game data is included. |
| Alienation | game package (PKG) | `saulob/alienation-pc` | The game itself is not included : bring your own legally obtained, supported Alienation PS4 package. |
| Alone in the Dark | game data files | `nayo186/AloneInTheDarkClassicReborn` | No game files are included with this project: you need your own copies. |
| Alone in the Dark | game data files | `spacefarergames/AloneInTheDarkReHaunted` | The game data files are not included. |
| Amnesia: The Dark Descent | game data files | `OSS-Cosmic/AmnesiaTheDarkDescent` | You need the retail game |
| Amped 2 | disc image (ISO/CHD) | `bertibertig/Amped2-Recomp` | no game data needed. |
| Amped 2 | disc image (ISO/CHD) | `Nico-D-eu/RE-Amped2` | No game files in any download ✅ |
| Animal Crossing: City Folk | disc image (ISO/CHD) | `rob646464/city-folk-recompiled` | Building the shipped program needs no game data. |
| Animal Crossing: New Horizons | game dump, keys and firmware | `Nycolazs/ACNHRecomp` | and it provides no game files: it only reads what you extracted from your own copy. |
| Ape Escape | disc image (ISO/CHD) | `nvd123-YT/ApeEscapeRecompiled` | You need your own legally obtained disc image (CHD/CUE/BIN). |
| Area 51 | game data files | `Source2Spy/area51-pc` | Do I need the original game data? |
| Armored Core | disc image (ISO/CHD) | `NeonLightning/AC1Recomp` | disc images are not included in the repository. |
| Armored Core V | Xbox 360 game dump | `GrayRats/ArmoredcoreV-Port` | Research project; no game data included. |
| Armored Core: Last Raven Portable | disc image (ISO/CHD) | `Sifayne/last-raven-recomp` | You supply your own dump of media you own. |
| Astral Chain | game dump, keys and firmware | `captainj-sparrow/astral-chain-pc-recomp` | No game files are included. |
| Astro Bot | decrypted game dump | `imnotsharingmyname/pcportastrobot` | No game files are in this repository or in the download , and none will be: no game executable, assets, shaders, keys, saves, or game artwork. |
| Asura's Wrath | disc image (ISO/CHD) | `Redgrave961/Vajra` | Obtain your own legally dumped copy of Asura's Wrath ( BLES01227 EU or BLUS30721 US disc folder or decrypted .iso ), plus any optional EU or US DLC .pkg + .rap files. |
| Banished | game data files | `tanepiper/unbanished` | Un-Banished contains no game content and cannot run without your copy. |
| Baroque | disc image (ISO/CHD) | `goodshepherd23/Baroque-PS1-Recompiled` | You must supply your own disc: the Japanese release SLPM-86328 as a CUE/BIN |
| Battle Arena Toshinden | disc image (ISO/CHD) | `mstan/BattleArenaToshindenRecomp` | Select your legally obtained USA BIN/CUE disc image in the launcher, use |
| Battle Engine Aquila | game data files | `dlprentice/onslaught-ce` | No game files are included. |
| Battlefield 1943 | Xbox 360 game dump | `papand7/Battlefield-1943-BC-Recompilation` | You must provide the files from your own legally acquired copy of the game to install or build. |
| Battlefield 1943 | Xbox 360 game dump | `TekRantGaming/Battlefield-1943-Reborn` | It is free, unofficial and open source , and it ships no game files : you bring your own Xbox 360 copy. |
| BattleTanx: Global Assault | ROM dump | `wootbeer/btgarecomp` | You need your own dump of the game to build or play this. |
| BattleTech: The Crescent Hawk's Inception | game data files | `Elthial/Crescent-Hawks-Inception-sdl-port` | No game data is bundled. |
| Battlezone: Rise of the Black Dogs | ROM dump | `wootbeer/bzrecomp` | You need your own dump of the game to build or play this. |
| Bayonetta 2 | game dump, keys and firmware | `K0NL/B2recomp` | The need for your own game dump is a technical requirement, not a |
| Bayonetta 2 | game dump, keys and firmware | `Zexyen/Moon-River` | The game's AArch64 executable is statically translated to C on your own PC from your own Switch dump, compiled with |
| Bayonetta 3 | game dump, keys and firmware | `Zexyen/Witch-Time` | No game data is distributed here. |
| Beach Spikers: Virtua Beach Volleyball | disc image (ISO/CHD) | `kobayashi90/beach_recomp` | included in this repository — bring your own legally-owned dump (see |
| Bejeweled Blitz Live | disc image (ISO/CHD) | `thefixinhixon/Re-Jeweled` | No game data is included in this repository or its releases. |
| Betrayal at Krondor | game data files | `stellargames/bakagain` | runs the original game's story, world, rules and art from your own copy of the game, and plays |
| Big Red Racing | game data files | `BigRedReport/bigredreport` | This port reads files from your own copy and does not include or distribute the game's data . |
| Black | disc image (ISO/CHD) | `Katon17/black-linux` | It includes no game code or data , and nothing can be played without your own .iso or default.xbe (see step 2). |
| Blast Corps | ROM dump | `djultra64/Power-Dozer` | On first launch, select your own Blast Corps USA Rev 1 ROM. |
| Blinx: The Time Sweeper | disc image (ISO/CHD) | `mstan/BlinxRecomp` | Supply your own supported NTSC-U game files. |
| Blood Money | disk image | `sanviler/BloodCash` | To play you need your own copy of Blood Money (see Game files). |
| Bloodborne | game package (PKG) | `ayozetr/bloodborne_linux` | No game files are included. |
| Bloodborne | game package (PKG) | `bhuaysan/bloodborne-linux` | You need your own dump of the game. |
| Bloodborne | game package (PKG) | `Supermedo/bloodborne_pc` | No game files are included. |
| Bloodborne | game package (PKG) | `deadinside28/bloodborne_pc` | No game files are included. |
| Bomberman Online | disc image (ISO/CHD) | `nvd123-YT/BombermanOnlineRecomp` | Release downloads are prebuilt: choose your own disc image once and press Play . |
| Brave Fencer Musashi | disc image (ISO/CHD) | `Blizz127/brave-fencer-musashi-decomp-port` | Supply your own disc image. |
| Burnout 3: Takedown | disc image (ISO/CHD) | `xenophobentx/takedawn` | No game data is included or distributed: no disc images, no textures, |
| Burnout 3: Takedown | disc image (ISO/CHD) | `u0rhs/burnout3-native` | We don't supply the ISO or any game files: the port reads your own |
| Burnout Revenge | Xbox 360 game dump | `shipa-2/Xerenge` | covered: it is EA's and Criterion's, and you need your own disc to play. |
| Burnout Revenge | Xbox 360 game dump | `secretpray/burnout-revenge` | Bring your own USA Xbox 360 disc image; the app installs the game for you. |
| Butterscotch | game data files | `baliebox4916/Butterscotch` | In order to use Butterscotch, you will need to provide your own game files. |
| Caligo Chaser | game data files | `rubble-za/Caligo-Chaser-DX` | You must bring your own game files |
| Carmageddon 2: Carpocalypse Now | game data files | `Link4Electronics/Carpocalypse2` | Both platforms below need the original game data; this repository ships none |
| Castlevania Chronicles | disc image (ISO/CHD) | `Spicywonda/castlevania-chronicles-recomp` | Bring your own USA disc. |
| Castlevania: Curse of Darkness | disc image (ISO/CHD) | `sergiomanzur/noble-archimedes` | Bring your own game (BYOG): no disc image, game executable, game assets or generated game implementation is provided. |
| Castlevania: Curse of Darkness | disc image (ISO/CHD) | `jmafort/CastlevaniaCOD-PC` | your own USA or European Xbox disc; see Required Game Version. |
| Castlevania: Rondo of Blood | game data files | `gminustwo/RondoRecomp` | No game data is included or committed. |
| Castlevania: Symphony of the Night | Xbox 360 game dump | `birabittoh/NocturneRecomp` | Place your legally dumped World XBLA package (the LIVE /STFS file) into game/ , then extract it: |
| Catacomb 3D | game data files | `ArnoAnsems/CatacombGL` | CatacombGL does not run standalone, but requires the original game data (levels, pictures, sounds, etc) to be present on the system. |
| Chaos Rings | game data files | `DuIslingr/CR1-U` | No game data is included. |
| Chaos Rings II | game data files | `DuIslingr/CR2-U` | - No game data is in this repository or the downloads - no art, audio, text, scripts or code |
| Chaos Rings III | game data files | `DuIslingr/CR3-U` | - No game data is in this repository or the downloads - no art, audio, text, scripts or code |
| Chaos Rings Omega | game data files | `DuIslingr/CRO-U` | No game data is included. |
| ChuChu Rocket! | disc image (ISO/CHD) | `TideGear/ChuChu-Rocket-Re-Nyastered` | Use your own lawfully obtained game files to generate the assets required to play. |
| Civilization Revolution | Xbox 360 game dump | `ReRevvedRecomp/rerevved` | - Game files: your own legally obtained Xbox 360 copy of Civilization |
| ClayFighter 63⅓ | ROM dump | `djultra64/ClayFighter64` | - BOTH of your own supported USA ROMs: ClayFighter 63⅓ AND ClayFighter: Sculptor's Cut. |
| Colin McRae Rally 04 launcher (rea-colin-mcrae-4) | game data files | `akitaonrails/rea-colin-mcrae-4` | This project contains no game files: you need your own copy of the game. |
| Colin McRae Rally 2005 launcher (rea-colin-mcrae-2005) | game data files | `akitaonrails/rea-colin-mcrae-2005` | This project contains no game files: you need your own copy of the game. |
| Colin McRae Rally 3 launcher (rea-colin-mcrae-3) | game data files | `akitaonrails/rea-colin-mcrae-3` | This project contains no game files: you need your own copy of the game. |
| Colin McRae Rally launcher (rea-colin-mcrae) | game data files | `akitaonrails/rea-colin-mcrae` | This project contains no game files: you need your own copy of the game. |
| Command & Conquer: Generals Zero Hour | game data files | `fbraz3/GeneralsX` | 🎮 Play Zero Hour at play.generalsx.org – Instant browser play (requires your own original game data files; multiplayer is currently desktop-only) |
| Command & Conquer: Red Alert 2 | game data files | `YuriPlanet/vera20k` | Make Yuri’s Revenge maps in your browser with your own game files. |
| Corridor 7: Alien Invasion | game data files | `jeddhor/EC7Wolf` | Rip your own disc into a cdaudio subdirectory: |
| Crackdown | Xbox 360 game dump | `saulob/crackdown-xbox360-recompiled` | No game files included : bring your own Crackdown disc. |
| Crash Bandicoot 2: Cortex Strikes Back | disc image (ISO/CHD) | `Alejandro-Estrada-1/crash2-native` | No game data or Sony BIOS is included. |
| Crash Bash | disc image (ISO/CHD) | `jake-r-r-w/crash_bash_decomp` | No game files, Sony SDK files or compilers are included. |
| Crash of the Titans | Xbox 360 game dump | `VitoMiguelF/crashott-pc` | No game files are included. |
| Crash Tag Team Racing | disc image (ISO/CHD) | `Miguel0827/Crash-Tag-Team-Racing-PC` | You always need your own disc. |
| Crash Team Racing: Nitro-Fueled | game package (PKG) | `Ryu7w7/OCTR-NitroFueled-PC` | No game files are included. |
| Crash Twinsanity | disc image (ISO/CHD) | `menaman123/TwinsanityEvolved` | this repository — you need your own disc image, which is read at run time. |
| Crash: Mind over Mutant | disc image (ISO/CHD) | `Maxilure/MindOver-Recomp` | No game files are included. |
| Crimson Skies: High Road to Revenge | disc image (ISO/CHD) | `saironbusatto/CrimsonSkiesRecomp` | No game assets are distributed. |
| Darkest Fear | game data files | `nitanmarcel/darkest-fear-libgdx` | The original game is not included. |
| Darkmere | disk image | `sanviler/Lightmere` | To play you need your own copy of Darkmere (see Game files). |
| Darkwatch | disc image (ISO/CHD) | `linkssy2/DarkwatchDarkerEdition` | Supply your own supported original Xbox disc. |
| Dead Nation | game package (PKG) | `rcostanza/dead-nation-ps4-recomp` | 🚨 No game files are included 🚨 |
| Dead or Alive 2 Ultimate | disc image (ISO/CHD) | `NoRain211/doa2u-re` | The public tests need no game files or lifter checkout: |
| Dead or Alive 3 | disc image (ISO/CHD) | `NoRain211/doa3-re` | computer builds it from your own disc. |
| Deception IV: The Nightmare Princess | game package (PKG) | `rcostanza/Deception-IV-NightmarePrincess-recomp` | 🚨 No game files are included 🚨 |
| Def Jam: Fight for NY | disc image (ISO/CHD) | `vyanhursky/DefJamFFNY-recomp` | It holds no game files: it checks your own copy and builds |
| Demon's Souls | disc image (ISO/CHD) | `JonathanDC64/Soulbrandt` | It has no game code, no game files, no Sony firmware and no keys; you make those from your own copy (docs/05). |
| Descent 3 | game data files | `DescentDevelopers/Descent3` | In order to use this, you must provide your own game files. |
| Deus Ex | game data files | `Grissyelda/dx-rust` | No game files are included |
| Diablo II | game data files | `psi29a/d2decomped` | You need your own Diablo II + Lord of Destruction game data. |
| Diablo III: Eternal Collection | game package (PKG) | `CaduGimenes/SanctuaryPort` | Then follow Getting your game ready with your own dump. |
| Dig Dug | ROM dump | `TekRantGaming/digdug-native` | You must supply your own ROMs. |
| Digimon Rumble Arena 2 | disc image (ISO/CHD) | `gabrielmedeiros1337/digimonra2-recomp` | Users must provide their own legally acquired GameCube game dump. |
| Digimon World 2 | disc image (ISO/CHD) | `Wyrelade/DW2-PC` | No game data is in this repository or its downloads; the banner |
| Digimon World 3 | disc image (ISO/CHD) | `ArmDucks/DigimonWorld3-Recomp` | Get a dump of your own disc as a .cue / .bin pair. |
| Digimon World 4 | disc image (ISO/CHD) | `lorransouzaaguiar/Digimon-World-4-Recomp` | from your own disc. |
| Dinosaur Planet | ROM dump | `n64hub/dinosaur-planet-recomp` | The repo holds no ROM, no asset from the game and no data extracted from it: you supply your own ROM, and nothing in |
| DiRT | game data files | `akitaonrails/rea-dirt` | This project contains no game files: you need your own copy of the game. |
| DiRT Rally | game data files | `akitaonrails/rea-dirt-rally` | This project contains no game files: you need your own copy of the game. |
| Disruptor | disc image (ISO/CHD) | `RecompTeam/DisruptorRecomp` | Bring your own game disc image. |
| DJMax Portable 3 | disc image (ISO/CHD) | `burnermanx/emotionalsense-p3` | No game data lives in this repository or in any download. |
| DoDonPachi | ROM dump | `CapsLock4284/DoDonPachi-Recomp` | You need your own ROM set: MAME's ddonpach (International, Master Ver. |
| Dogs of War | game data files | `voodatari/Dogs-of-War-Atari-ST-Recomp` | build/ : the ready-to-run files: dowport.exe (Windows) or dowport (Linux), original/ (empty: you put your own game files there), data/ (languages and support files), shaders/ , … |
| Donkey Kong Bananza | game dump, keys and firmware | `Lucas-blip-png/dkb-pc-recomp` | No game files are included, and none ever will be. |
| DonPachi | ROM dump | `CapsLock4284/DonPachi-Recomp` | You need your own copy of the arcade ROM set (MAME's donpachi.zip ). |
| Doom | game data files | `vanessakindell/wadsmoosh-plus` | WadSmoosh is not a general-purpose tool for merging Doom WADs; it is for merging retail content only - it was created in 2016 out of a desire for a "complete" retail version of … |
| Doom 3: BFG Edition | game data files | `klaussilveira/chocolate-doom3-bfg` | You will need the original game data files ( base/ directory, etc.) from a legitimate copy of Doom 3: BFG Edition to run Chocolate DOOM-3-BFG. |
| Doom 64 | ROM dump | `atsb/Doom64EX-Plus` | Doom 64 EX+ requires asset files from your legally owned copy of the official DOOM 64 remaster (e.g., from Steam or GOG). |
| Doraemon 3: Nobita no Machi SOS! | ROM dump | `citrongames/Dora64-3` | The game ROM is not included. |
| Doraemon: Nobita to Mittsu no Seireiseki | ROM dump | `citrongames/Dora64` | ROMs are not included. |
| Double Dragon II: The Revenge | ROM dump | `gabbycat4/DD2Recomp` | You need your own ROM. |
| Downhill Domination | disc image (ISO/CHD) | `skuza-oss/downhill-revived` | - To play you need your own dump of the USA disc. |
| Dragon Ball Z: Budokai Tenkaichi 3 | disc image (ISO/CHD) | `z3xox/Tenkaichi3Decomp` | you need your own disc. |
| Dragon Ball Z: Budokai Tenkaichi 4 | disc image (ISO/CHD) | `NauTaro/DBZ-BT4-Tag-Team-Decomp` | Installation requires your own compatible Spanish or English BT4 ISO; disc images and extracted game data are not distributed here. |
| Dragon Ball Z: Burst Limit | Xbox 360 game dump | `iExplosiveRage/DBZ-Burst-Limit-Recompiled` | achievement game sound SYSTEM SE:17 With achievement sound = "game" : which of the game's sound effects, as BANK:cue (F1 GAME Game sound picks one), played from your own game fi… |
| Dragon Quest IX: Sentinels of the Starry Skies | ROM dump | `sackchief/dqix-enhanced` | - Built from your own cartridge. |
| Dragon Quest VIII: Journey of the Cursed King | disc image (ISO/CHD) | `Sinan-Karakaya/DQ8-Recompiled` | - a disc image (an .iso file) made from your own copy of the North American |
| Dragon's Crown Pro | game package (PKG) | `Nezara/OpenCrown-PC` | No game files are included, and none will ever be. |
| Duke Nukem | game data files | `PaulloDEC/techbot` | No game data is included. |
| Dune 2000 | game data files | `OpenD2K/opend2k` | The original Dune 2000 game data is not part of this project — you need your own copy (Gruntmods Edition). |
| Earth 2140 | game data files | `OpenE2140/OpenE2140` | This project does not include any libre assets and original game files are required to run this project. |
| EarthBound | ROM dump | `rages4calm/earthbound-companion` | Game setup still requires your own ROM to produce playable data. |
| Earthsiege 2 | game data files | `kevinfoley/Herculan` | To use the HERCULAN Engine, you will need a copy of the original game files. |
| Eglantine | game dump, keys and firmware | `Eglantine-Community/Eglantine` | Eglantine does not distribute copyrighted games, firmware, encryption keys or any other proprietary Nintendo material, and we do not ask or encourage anyone to share them. |
| El Chavo Kart | Xbox 360 game dump | `saulob/el-chavo-kart-recompiled` | No game files included : bring your own legitimate El Chavo Kart (USA) Xbox 360 game. |
| Enchanted Arms | Xbox 360 game dump | `IAndrewJJ/EnchantedArmsRecomp` | You’ll need Windows 10 or 11, your own supported USA/Europe Xbox 360 ISO, and around 20 GB of free space beyond the ISO. |
| Espgaluda II Black Label | Xbox 360 game dump | `cerroverb/espgaluda2-recomp` | No game data is included. |
| F-Zero | ROM dump | `craigshaw/FZeroRecomp` | You supply your own cartridge dump. |
| F-Zero GX | disc image (ISO/CHD) | `Mabec-games/F-ZERO-GLINUX` | Bring your own F-ZERO GX USA ( GFZE01 ) or PAL ( GFZP01 ) image in ISO or RVZ format. |
| Fable II | Xbox 360 game dump | `darokk/Fable-2-Recomp` | The download holds no game content . |
| FIFA Street | Xbox 360 game dump | `samuelit0davila/fifa-street-pc-port` | Game Your own FIFA Street (2012) Xbox 360 ISO |
| FIFA Street | Xbox 360 game dump | `Ken5998/fifa-street-arm64` | You need your own FIFA Street (2012) disc image for Xbox 360, and the |
| Fight Night Round 3 | Xbox 360 game dump | `djultra64/Fight-Night-Round-3-Recomp` | You must supply your own supported USA game data. |
| Fighters Megamix | disc image (ISO/CHD) | `tmcleroy/fighters-megamix-recomp` | No game files are included. |
| Fighting Vipers | disc image (ISO/CHD) | `tmcleroy/fighting-vipers-recomp` | No game files are included. |
| Final Fantasy III (3D Remake) | game data files | `ausnick2001/OpenFF3-Enhanced` | A save.bin of your own is never overwritten; the conversion is then written as save.from-steam.bin . |
| Final Fantasy Tactics Advance | ROM dump | `DragonautMk/FFTA-DE-ReBuild` | Choose your own FFTA USA/Europe ROM on first launch. |
| Final Fantasy Tactics Advance | ROM dump | `Jorge262007/FFTARecomp` | Instead of running in an emulator, the game is recompiled from your own ROM, so it runs smoothly, needs no BIOS, and gets modern options. |
| Final Fantasy Tactics Advance | ROM dump | `james2doyle/ffta-recomp` | Release builds are ROM-less: download one, supply your own legally obtained |
| Fire Emblem: Awakening | ROM dump | `Zelkin1/fe-awakening-recomp` | You need your own legally obtained dump of the game. |
| Fire Emblem: Fortune's Weave | game dump, keys and firmware | `metrist38/fefw-recomp` | No game files are included or downloadable here. |
| Fire Emblem: Fortune's Weave | game dump, keys and firmware | `XiONDiGiTaL/emblemweave` | EmblemWeave contains no game code, no game assets, no firmware and no keys, and downloads none of them. |
| Fire Emblem: Three Houses | game data files | `Rio77/fe3h-deck-recomp` | No game files, DLC, generated game code, extracted game shaders, console fonts or saves are included. |
| Fist of the North Star: Lost Paradise | game package (PKG) | `ItalianKuze/port-ga-gotoku` | No game files are included. |
| Forza Horizon | Xbox 360 game dump | `FH1-ReImagined/ForzaHorizon1-ReImagined` | - Your own copy of Forza Horizon: a disc image, a Games on Demand package, or an extracted folder. |
| Forza Horizon | Xbox 360 game dump | `arcanite24/pinyon-shift` | your PC from your own disc and installed on your own device. |
| Forza Horizon | disc image (ISO/CHD) | `Ken5998/pinyon-shift-arm64` | your own disc. |
| Forza Horizon | Xbox 360 game dump | `Ken5998/fh1-reimagined-arm64` | You need your own Forza Horizon for Xbox 360 : disc 1 as an ISO and, |
| Forza Horizon 2 | Xbox 360 game dump | `Ken5998/fh2-recompiled-arm64` | You need an ISO of your own Forza Horizon 2 for Xbox 360 , USA edition |
| Forza Motorsport 2 | Xbox 360 game dump | `zer0ducksgiven/Forza-Motorsport-2-ReGPU` | No game data is included: you need your own copy of the disc. |
| Forza Motorsport 3 | Xbox 360 game dump | `braaap-stututu/FM3-ReGPU` | You need your own disc dump. |
| Fox Ranger | game data files | `second-save/fox-ranger-recomp-translation` | To play, you must provide the original game data files from a legitimate copy of Fox Ranger (1992 DOS): |
| FTL: Faster Than Light | game data files | `naparuba-retro/ftl-ios-recomp` | Each release has two packages with their own Python; no game content inside , you still need your own IPA: |
| Future Cop: L.A.P.D. | game data files | `RadiatorTwo/future_rust_cop` | ( cargo test --release ) need no game files. |
| Fuzion Frenzy | disc image (ISO/CHD) | `abilliontokens/fuzionfrenzy-recomp` | Bring your own disc. |
| Galaxy Angel II: Zettai Ryōiki no Tobira | disc image (ISO/CHD) | `ObeseCatLord/Galaxy-Angel-II-PC` | You need your own disc images of the Japanese releases (five discs). |
| Galerians | disc image (ISO/CHD) | `goodshepherd23/Galerians-Recompiled` | You must supply your own Galerians (USA) discs as CUE/BIN dumps: |
| Gauntlet Dark Legacy | disc image (ISO/CHD) | `jeddhor/GauntletDLRedone` | No game files are included or downloaded. |
| Gauntlet Dark Legacy | disc image (ISO/CHD) | `sabishii-bit/Gauntlet-Dark-Legacy-PC-Port` | Requires your own USA GameCube disc image ( GUNE5D ). |
| Gears of War 2 | Xbox 360 game dump | `santiquiroz/gears-of-war-2-pc-port` | - [x] Install from your own .iso on PC (0.3.6) and on Android (0.2.6) |
| Gears of War 3 | Xbox 360 game dump | `GloriousEggroll/squarehole360` | No game content is included. |
| Genma Onimusha | disc image (ISO/CHD) | `sloppinheimer/genma-onimusha-port` | No game files are included. |
| Glover | ROM dump | `ThatGuyMcd/Glover-R` | You'll need your own unmodified USA ROM . |
| God Hand | disc image (ISO/CHD) | `God-Hand-Rearmed/God-Hand-Rearmed` | No game files included! |
| God of War III Remastered | game package (PKG) | `FelipePrado0/SpartanPort` | No game files are included. |
| God of War: Sons of Sparta | game package (PKG) | `saulob/god-of-war-sons-of-sparta-pc` | The game itself is not included : bring your own legally obtained God of War: Sons of Sparta PS4 package. |
| GODZILLA | game package (PKG) | `gminustwo/minustwo` | No game files are included. |
| Golden Sun | ROM dump | `Shmargus/GSRecomp` | legally obtained USA/Europe ROMs; the game code is generated from them on your |
| Golden Sun: Dark Dawn | ROM dump | `BoneyKK/Bright-Dawn` | Everything Bright Dawn takes from the game is read from your own ROM on your |
| GoldenEye 007 | ROM dump | `podulator/GoldenEye64Recomp` | - Your own GoldenEye 007 NTSC-U ROM dump, big-endian .z64 , |
| Gorky 17 | game data files | `m1ome/opengorky` | You need the original game files (for example the GOG version). |
| Gothic 2: Night of the Raven | game data files | `Try/OpenGothic` | Gothic 2: Night of the Raven is required as OpenGothic does not provide any built-in game assets or scripts. |
| Gradius | game data files | `truizsanchez/nemesio` | It plays from your own cartridge : the art, the terrain, the music and the tables are |
| Gran Turismo 2 | disc image (ISO/CHD) | `dubrovskiy-yevhen-stakelogic/gt-2-pc` | Supply your own supported disc images. |
| Gran Turismo 3 A-Spec | disc image (ISO/CHD) | `matt-pulsipher/GT3-revisited` | content is read from your own disc at runtime. |
| Gran Turismo 4 | disc image (ISO/CHD) | `matt-pulsipher/GT4-revisited` | code, data or assets: everything is read at runtime from your own disc image. |
| Gran Turismo 6 | disc image (ISO/CHD) | `Mabec-games/Gran-Turismo-6-PC` | No game files, firmware or keys are included or |
| Grand Prix Circuit | game data files | `UgaTEC/grand-prix-circuit-recomp` | To play the game, you must provide the game data files from your own legally purchased copy of Grand Prix Circuit (e.g. |
| Grand Theft Auto | game data files | `Txukie/joyride` | GTA: London 1969 — from your own disc: a BIN/CUE image (its music is |
| Grand Theft Auto 2 | game data files | `reG2-project/reG2` | No game data included. |
| Grand Theft Auto III | game data files | `leanndroguedes/re3-19feb21` | - re3 requires PC game assets to work, so you must own a copy of GTA III. |
| Grand Theft Auto: Chinatown Wars | game data files | `official-kryo-to/ctw-native` | Building needs no game files; running does. |
| Grand Theft Auto: Vice City Stories | disc image (ISO/CHD) | `theurbanninja1993-sketch/vcs-recomp` | machine, from your own disc. |
| Gravity Rush Remastered | game package (PKG) | `rodrigojacarei/grr_pc` | You must dump the following files from your legally purchased copy of Gravity Rush Remastered (CUSA01130) on PlayStation 4: |
| Gravity Rush Remastered | game package (PKG) | `qnfn/GRport` | GRport contains no game files : you need your own copy of the |
| GTI Club: Corso Italiano | ROM dump | `spita90/konami-viper-recomp` | They hold no game code: they build the ports on your computer from your own dumps, in |
| GUNDAM VERSUS | game package (PKG) | `johnnygentoo/gvport` | No game files are included, and none will ever be. |
| Gunship 2000 | game data files | `provector/goship2000-port` | You must supply files from your own legitimately obtained copy of Gunship 2000. |
| Gunstar Heroes | game data files | `1nputs/gunstars` | Bring your own cartridge dump. |
| GunZ: The Duel | game data files | `OpenRsG/GunZRs` | No game files are included (the demo and screenshots are captures for illustration). |
| Half-Life | game data files | `FWGS/xash3d-fwgs` | The engine test binary requires no game assets. |
| Halo: Combat Evolved | disc image (ISO/CHD) | `OpenCommunityEdition/OpenCE` | No game data is included. |
| Halo: Combat Evolved | disc image (ISO/CHD) | `PeterRichardsonGolf/Halo-CE-Arena-Evolved` | - A disc image you made from your own Xbox disc of Halo: Combat Evolved ( .iso or .xiso ). |
| Harvest Moon: Animal Parade | disc image (ISO/CHD) | `RodoLy/HarvestMoonAnimalParadeRecomp` | You need your own disc: Harvest Moon: Animal |
| Haunting Ground | disc image (ISO/CHD) | `N900x4/HauntingGround-Recomp-Project` | your PC from an ISO of your own disc . |
| Hellnight | disc image (ISO/CHD) | `goodshepherd23/Hellnight-Recompiled` | You must supply your own Hellnight (Europe) disc, serial SLES-01562 , as a |
| Hot Shots Tennis | disc image (ISO/CHD) | `FIZL0/opentennis` | Play in your browser: (you pick your own ISO; nothing is uploaded). |
| Hot Wheels: Velocity X | disc image (ISO/CHD) | `Alaxend0l/HWVX-SDL` | Tests need no game data or window, and link only the transport: |
| Hydro Thunder Hurricane | Xbox 360 game dump | `monscriser/HydroThunderPORT` | Original game files, DLC and title updates are not included. |
| Hyrule Warriors: Age of Calamity | game dump, keys and firmware | `Azzulin/EXCUUUUSE-ME-PRINCESS-` | No game files are included. |
| Hyrule Warriors: Definitive Edition | game dump, keys and firmware | `blocker-3/HWDER` | You need your own game dump ( .nsp ) and prod.keys from your own Switch, and optionally update |
| Icarus: Sanctuary of the Gods | game data files | `second-save/icarus-recomp` | The playable game is only ever built locally from your own discs. |
| ICO | disc image (ISO/CHD) | `nathanialf/ico-pc` | You need your own copy of one of the seven discs |
| Incubation | game data files | `retro-gaming-tools/inc-tiro-twm-rust` | No game data is included. |
| inFAMOUS First Light | game package (PKG) | `VantageEX/infamous-first-light-pc` | Dumping your game: on your own PS4 with GoldHEN, dump the game (and its update, if any) with a homebrew dumper such as Itemzflow, and copy the folder to the PC. |
| inFAMOUS Second Son | game package (PKG) | `Liondarkz/issn_pc` | No game files are included : you need a dump of your own copy (CUSA00223 US or CUSA00004 EU). |
| inFAMOUS Second Son | game package (PKG) | `HayatoG/iss_pc` | Put your own DLC packages ( .pkg ) or the DLC folders of your dump (with sce sys/param.sfo ) in dlc/ , inside the data folder. |
| Initial D Arcade Stage 3 | ROM dump | `akitaonrails/rea-teknoparrot-initial-d-series` | No game files are included or downloaded. |
| International Superstar Soccer 2000 | ROM dump | `djultra64/ISS2000` | At first launch, choose your own supported ROM. |
| International Superstar Soccer Deluxe | ROM dump | `sergiomanzur/issd-native` | Provide your own dumped cartridge image matching this supported revision: |
| It Lurks Below | game data files | `SourceCodeDeleted/We_Lurk_below_Mod` | No game data is included. |
| James Pond 2: Codename RoboCod | disk image | `griches/JamesPond2RobocodRecomp` | No game data is included. |
| Jane's Fighters Anthology | game data files | `john-overton/T.O.R.E-Fighters` | Bring your own retail copy, no retail game data ships in this |
| Jet Set Radio Future | disc image (ISO/CHD) | `JuMatt/JetSetRadioFuture-Unleashed` | machine from your own disc. |
| Jet Set Radio Future | disc image (ISO/CHD) | `spriteice/JSRF-PC` | code from your own disc. |
| Justice League Heroes | disc image (ISO/CHD) | `GhostDucky13/Speed-Force-Justice-League-Heroes-Windows-Recompilation` | - Your own dumps (disc images) of: |
| Ken Griffey Jr.'s Slugfest | ROM dump | `CalenCyr/SlugfestRecompiled` | You need your own ROM; none is included. |
| Kenshi | game data files | `VlcekM/MeitouClient` | No game assets are shipped; an installed legal copy is required. |
| Killer Instinct | ROM dump | `thefixinhixon/UltraCombo` | No game files are included. |
| Killzone | disc image (ISO/CHD) | `gustavomorinaga/project-vekta` | - Your own Killzone HD (NPUA80856, the US edition), installed from your own Killzone Trilogy disc or bought on |
| Kirby: Nightmare in Dream Land | ROM dump | `sweatyeggs69/KNID` | You need your own legally dumped ROM of |
| Knack | game package (PKG) | `AbdelmoumenDeghbouche/knack_pc` | No game files are included. |
| Knack 2 | game package (PKG) | `Hyant4/Knack-II-pc-port` | Need to extract your own PKG? |
| Lagoon | ROM dump | `rages4calm/LagoonSNESRecomp` | Build your own X68000 export locally; do not redistribute its embedded game/firmware payload. |
| Lamborghini | disc image (ISO/CHD) | `trev82usa/Lamborghini-static-recomp` | No game files are included. |
| Legoland | game data files | `facundosterzerforino/legoland-port` | No game data is included: |
| Lemmings | game data files | `sectroyer/lem_port` | The original game files are not included and never will be. |
| Lichii | game dump, keys and firmware | `zortos293/Lichii` | Games, keys and firmware are not included. |
| Little Big Adventure 2 | game data files | `LBALab/lba2-classic-community` | No game assets are included. |
| LovePlus+ | ROM dump | `gage-marshall/lp-engine` | You need your own dump of LovePlus+ (Japanese release, game code BOXJ) as an .nds file. |
| Luigi's Mansion | disc image (ISO/CHD) | `rob646464/luigis-mansion-recompiled` | No game data is included. |
| Luigi's Mansion 3 | game dump, keys and firmware | `Zexyen/Hotel-Luigi` | What you dump from your own console |
| Magic: The Gathering | game data files | `b0realis/ShandalarGodot` | when you install the skin from your own copy of the original game. |
| Mario & Luigi: Brothership | game dump, keys and firmware | `Coaltergeist/Brothership-Recomp` | download is a launcher that installs the game from your own files: it unpacks your dump, translates and compiles the |
| Mario & Luigi: Superstar Saga | ROM dump | `sweatyeggs69/SuperSaga` | You need your own legally dumped ROM of |
| Mario Kart 7 | ROM dump | `nvd123-YT/MK7Recomp` | No game ROM, generated title-specific C code, compiled game library, copyrighted game assets, or other game data is distributed. |
| Mario Kart 8 Deluxe | game dump, keys and firmware | `galarianpikachu2021-hue/Racing-8-DX-Recomp` | You supply your own legally obtained game dump, keys and firmware; this project ships none of them, |
| Mario Kart 8 Deluxe | game dump, keys and firmware | `Vnnc1/MK8-online` | Bring your own game files and console keys. |
| Mario Kart Arcade GP | ROM dump | `akitaonrails/rea-teknoparrot-nintendo-series` | No game files are included or downloaded. |
| Mario Kart DS | ROM dump | `AlonsoTlol/DS-Kart-Recompiled` | generated on your PC from your own cartridge. |
| Mario Kart Wii | disc image (ISO/CHD) | `dorPXP/driftdroid` | always come from your own disc. |
| Mario Kart: Double Dash!! | disc image (ISO/CHD) | `slex2jf/Project-Tandem-Linux` | - No game ISO included. |
| Mario Kart: Super Circuit | ROM dump | `arcanite24/mksc-neo` | No game content is included: on |
| Mario Strikers Charged | disc image (ISO/CHD) | `previouslevelgames/recharged` | The downloads contain no game files. |
| Marvel Ultimate Alliance | Xbox 360 game dump | `saulob/marvel-ultimate-alliance-bundle-recompiled` | No game files included : bring your own Xbox 360 disc images. |
| Marvel Ultimate Alliance 3: The Black Order | game dump, keys and firmware | `Jazzneo/Marvel-Ultimate-Alliance-3-recomp` | No game files are included or ever committed, and the releases hold no game code: the game code is recompiled from |
| MDK | game data files | `nautilusbits/mdk-sdl` | isn't part of the port: you need your own unpacked copy, besides the retail game (menus, fonts and |
| MechWarrior | game data files | `Elthial/Mechwarrior-sdl-port` | A legally obtained original game installation is required. |
| MechWarrior 3 | game data files | `telltaleatheist/mw3-re` | No game files are included. |
| MediEvil | disc image (ISO/CHD) | `BlackLabelHQ/MediEvilRecomp` | Add legally owned game files to disc. |
| MediEvil (2019) | game package (PKG) | `BevelTipDrip/medievil_2019_pc_port` | No game files are included. |
| Megami Ibunroku Persona Digital Collection | game data files | `second-save/persona-digital-collection-recomp` | No game data is included. |
| Metal Gear: Ghost Babel | ROM dump | `msantana-01/Metal-Gear-Ghost-Babel-Recomp` | No game data is downloaded or shipped here: you provide |
| Metroid Dread | game dump, keys and firmware | `yozander2009-stack/Metroid-Dread-Recomp` | No game files are included. |
| Metroid Fusion | ROM dump | `sweatyeggs69/MetroFuse` | You need your own legally dumped ROM of |
| Metroid Prime 4: Beyond | game dump, keys and firmware | `linuxopt/mp4-recomp` | Reads your own game files and translates every shader in |
| Metroid Prime Remastered | game dump, keys and firmware | `gminustwo/primerecomp` | No game files are included. |
| Metroid: Zero Mission | ROM dump | `sweatyeggs69/MetroZero` | You need your own legally dumped ROM of |
| Micro Maniacs | disc image (ISO/CHD) | `Taktloss/MicroManRecomp` | On first start it asks for your own disc |
| Midnight Club 3: DUB Edition Remix | disc image (ISO/CHD) | `dea7hsmiless/Midnight-Club-3-ReDUB` | Bring your own original Xbox Remix game files. |
| Midtown Madness 3 | disc image (ISO/CHD) | `Ken5998/mm3-recomp-arm64` | The launcher builds the game on the handheld from your own disc. |
| Mirror's Edge | game data files | `MoonCellar-Team/Glassline` | No game files are included : you need your own copy of the iPad version. |
| Mizzurna Falls | disc image (ISO/CHD) | `ArnautDaniel/OpenMizzurna` | None of the game's data is here: you need your own copy of the English disc (a .cue / .bin image). |
| MOBILE SUIT GUNDAM BATTLE OPERATION Code Fairy | game package (PKG) | `HekamiAeon/GBO-Code-Fairy-PS4RT` | Prepare your own plaintext CUSA28763 game directory, containing eboot.bin , sce sys/param.sfo , sce module/ and the game data. |
| Monster Hunter 3 Ultimate | game dump | `SilversRayGA/Cha-Cha-Plus` | No game files are included. |
| Monster Hunter 4 Ultimate | ROM dump | `lavilao/4u-native-arm32` | folder with your own DLC .cia . |
| Monster Hunter Freedom Unite | disc image (ISO/CHD) | `Mango77x/MHForever` | No game assets are included or downloaded: no disc image, textures, models, audio, text or saves. |
| MOTHER 3 | ROM dump | `xXGhostPantsXx/Mother3PC` | YOU HAVE to provide your own gba.bin and rom! |
| Moto Racer | game data files | `segovia-no/MotoRacerRecomp` | The downloads on the Releases page contain only the runtime and the build tools — no game code, no game assets and nothing translated from game.EXE . |
| Motocross Madness 2 | game data files | `crspytopgn/openmcm2` | on your computer and never uploaded, and the page holds no game data. |
| Motorhead | game data files | `RadiatorTwo/motorhead_rust` | cargo test --release runs the tests and needs no game files. |
| Namco 2x Systems | ROM dump | `spacestate1/namco22-decompile` | from your own copy of the game files. |
| NANACA†CRASH!! | game data files | `Nyaldee/nanaca-crash` | This repository and its releases contain no copyrighted file : no game assets, no original code. |
| Naruto: Clash of Ninja | disc image (ISO/CHD) | `mapleleafjack/ClashOfNinja-recomp` | Native Windows and macOS builds of five GameCube games, made from your own disc. |
| NBA Street Vol. 2 | disc image (ISO/CHD) | `luckvj/streetball-revival` | Make a disc image of your own copy of the game: the USA PlayStation 2 |
| Need for Speed: Most Wanted | disc image (ISO/CHD) | `Katon17/nfsmw-linux` | You will need your own Xbox game ISO to build it. |
| Need for Speed: Underground 2 | game data files | `j0braun/overbright` | No game files are included: you need your own PC copy of the game. |
| Neo Drift Out: New Technology | ROM dump | `Pigmassacre/neodriftenhanced` | is derived locally from your own ROM files into data/ (ignored by git). |
| New Super Mario Bros. 2 | ROM dump | `HassanB48/nsmb2-linux-recompiled` | The game's code is recompiled from your own decrypted European cartridge. |
| New Super Mario Bros. Wii | disc image (ISO/CHD) | `WitherBlitz/NSMB-Wii-Recompilation` | You supply those from your own disc. |
| NFL Blitz 2003 | disc image (ISO/CHD) | `8bitninja64/NFLBlitz2003-PC` | recompilation: the game's PowerPC executable is translated to C++ from your own disc image and |
| NHL Hitz 2003 | disc image (ISO/CHD) | `dalves408/nhlhitz2003recomp` | No game data is included. |
| NHL Hitz Pro | disc image (ISO/CHD) | `dalves408/nhlhitzpro-recomp` | You need your own copy of the Xbox disc. |
| Nightmare Creatures | disc image (ISO/CHD) | `Heromachine/NightmareCreatures-Recompilation` | Supply your own complete disc dump (CUE with its tracks, or CHD). |
| Ninja Gaiden Black | disc image (ISO/CHD) | `gamboozino/ngbrecomp` | Choose your own disc image or extracted game folder on first start. |
| Ninja Gaiden II | Xbox 360 game dump | `gamboozino/ng2recomp` | These files, from your own console or discs. |
| Nox | game data files | `opennox/opennox` | We do not condone piracy in any way, shape or form and encourage users to legally own the original game. |
| OpenArena | game data files | `Bishop-333/OmegA-engine` | This repository does not contain any game content so in order to play you must copy the resulting binaries into your existing OpenArena installation |
| Operation Body Count | game data files | `jeddhor/OBCR` | The tests that need no game data cover the parsers (including property tests against malformed input), the simulation's rules, the QOA codec, the disc reader, the mixer, the con… |
| Orbitals | game dump, keys and firmware | `Dimi-Sama/OrbitalsPCRecomp` | It contains no game files, no game code, no keys and no firmware , and downloads none. |
| OutRun 2006: Coast 2 Coast launcher (rea-outrun-2006) | game data files | `akitaonrails/rea-outrun-2006` | This project contains no game files: you need your own copy of the game. |
| OutRunners | ROM dump | `cheviman/outrunners-port` | This repository contains no game data: you bring your own ROM set (MAME's orunners , World), and the game takes |
| Panzer Dragoon Orta | disc image (ISO/CHD) | `almost-drowned-rat/Orta-Recompiled` | You need your own copy of the game (PAL disc). |
| Paper Mario The Thousand-Year Door | disc image (ISO/CHD) | `LLCOOLT/paper-cut` | To make one from your own disc, see Dolphin's guide to ripping games. |
| PaRappa The Rapper | disc image (ISO/CHD) | `kirby1237/PaRappaTheRapperRecomp` | You must own the original game. |
| Parasite Eve | disc image (ISO/CHD) | `khasinski/parasite-eve-pc` | You need your own North American CUE/BIN or CHD images , or the Japanese ones (SLPS-01230/01231). |
| Parasite Eve II | disc image (ISO/CHD) | `khasinski/parasite-eve-ii-pc` | Your own North American CUE/BIN images of both discs . |
| Perfect Dark | ROM dump | `n64hub/perfect-dark-recomp` | It is not an emulator and it contains no game data: you supply your own ROM. |
| Phantasy Star IV: The End of the Millennium | game data files | `MotaviaWorks/PSIVRecomp` | You need your own dump of the USA |
| Pharaoh | game data files | `dalerank/Akhenaten` | You need the original game data. |
| Pinball Fantasies | disk image | `moechofe/AmigaRecomp` | A collection of native Windows, Linux and macOS executables that run Amiga games from your own disk images, with some quality-of-life improvements. |
| Plants vs. Zombies | game data files | `wszqkzqk/PvZ-Portable` | Try the WebAssembly build directly in your browser (you still need your own game data files). |
| PlayStation 1 | disc image (ISO/CHD) | `stenzek/duckstation` | A ROM image is not provided with the emulator for legal reasons, you should dump this from your own console using Caetla or other means. |
| Pokemon Black | ROM dump | `Project-Holon/eidos` | This repository contains no game assets or decompiled game source code; it compiles source from aletheia and loads assets extracted from your own ROM at runtime. |
| Pokemon Brilliant Diamond | game dump, keys and firmware | `Veemyu/strahlender-xnu` | - App icons generated from your own game data, in every language of the game. |
| Pokemon Emerald | ROM dump | `marcoscodas/bravely-emerald` | You build the game yourself from a dump of your own cartridge, |
| Pokemon FireRed | ROM dump | `mamesj/fulldex` | You bring your own ROMs: |
| Pokemon Legends: Arceus | game dump, keys and firmware | `fabioschmidt01/PokeL-ARecomp` | You must dump your legally purchased game ( .nsp / .xci + update 1.1.1) and prod.keys from your own console. |
| Pokemon Legends: Z-A | game dump, keys and firmware | `Hexveil404/PokeZ-ARecomp` | Setup prepares the private UI resource automatically from your own game files. |
| Pokemon Mystery Dungeon: Red Rescue Team | ROM dump | `Spacekillerz/PMDRedRescueTeamRecomp` | No game data is included or distributed. |
| Pokemon Platinum | ROM dump | `xgcModding/platinum` | You'll need your own ROM; it isn't included. |
| Pokemon Pokopia | game dump, keys and firmware | `Dittobyte/Recompia` | It holds no game files: the game is built on the phone from your own dump, with no PC needed. |
| Pokemon Stadium | ROM dump | `team-hippodrome/stadion` | - Full Transfer Pak support with your own Game Boy ROMs and saves. |
| Pokemon Trading Card Game 2 | ROM dump | `brianblakely/pokemon-card-game-2-native-port` | from your own ROM at run time. |
| Pokemon XD: Gale of Darkness | disc image (ISO/CHD) | `imyourhuckleberryponcho/Pokemon-XD-PC-Port` | Your own discs are only read, never |
| Pokémon Colosseum | disc image (ISO/CHD) | `chasem-dev/orre-launcher` | No game data is in any of those repositories, and the build needs none: the player's disc is read when the game runs. |
| Pokémon Mystery Dungeon: Explorers of Sky | ROM dump | `DarthMDev/pmd-sky-recomp` | Open SkyRecompiled, choose Import ROM from Files , and select your own |
| Pokémon Pinball | ROM dump | `ReiniShari/Pinball-NS` | It contains no part of the game: it runs the ROM dumped from your own cartridge. |
| Pokémon Scarlet | game dump, keys and firmware | `privacymatters42069-del/PokiNative` | Quick start: Use your own XCI, the 4.0.0 update, and prod.keys ; build with PokiNative's launcher or RecompLauncher. |
| PokéPark 2: Wonders Beyond | disc image (ISO/CHD) | `eliasm4r/WondersBeyondRecomp` | No game files are included. |
| Pool of Radiance | game data files | `retro-ware/por-go` | No game data is included. |
| Prince of Persia 2: The Shadow and the Flame | game data files | `dmucli/pop2-port` | No game data is included : you play from your own copy of the game. |
| Punch-Out!! | disc image (ISO/CHD) | `Mr-Shizzy/Punch-Drunk` | No game files are included. |
| Quake III Arena | game data files | `ec-/Quake3e` | This repository does not contain any game content so in order to play you must copy the resulting binaries into your existing Quake III Arena installation |
| Quarantine | game data files | `second-save/quarantine-recomp` | This repository and the downloads contain no game data. |
| R4: Ridge Racer Type 4 | disc image (ISO/CHD) | `khasinski/ridge-racer-type-4-pc` | You need your own European (PAL) or Japanese CUE/BIN image of the game |
| R4: Ridge Racer Type 4 | disc image (ISO/CHD) | `omegakatana92/RidgeRacer4Recomp` | BIOS , then Browse to your own legally obtained supported PS1 BIOS dump. |
| Rad Mobile | ROM dump | `akitaonrails/rea-rad-mobile` | You need your own Rad Mobile ROM zip. |
| Rampage: Total Destruction | disc image (ISO/CHD) | `jjmhalew/RampageRE` | your own disc : no game files are included in this repository. |
| Rampage: World Tour | ROM dump | `sp00nznet/Rampage` | You need your own USA ROM of either game as a .z64 file (big-endian, the usual No-Intro dump: |
| Ratchet & Clank | disc image (ISO/CHD) | `re-rac/rerac-launcher` | It extracts the game data from your own disc image and starts the game. |
| Ratchet & Clank | disc image (ISO/CHD) | `OpenRAC/OpenRAC` | - No game files included: models, textures, sound and levels come from your own disc. |
| Rayman 3 HD | Xbox 360 game dump | `MysteriousAeon/rayman3-hd-recompiled` | No game files are included. |
| RC Revenge Pro | disc image (ISO/CHD) | `BTTFForever/rc-revenge-pro-re-amped` | - The rest as below: network access on the first configure, disk space, your own disc image. |
| Real Steel | Xbox 360 game dump | `tokeneffortports/ReCompiledSteel` | No game files included : bring your own copy of Real Steel from your Xbox 360. |
| Recoil | game data files | `RadiatorTwo/rustcoil` | ( cargo test --release ) need no game files. |
| Resident Evil Code: Veronica X | disc image (ISO/CHD) | `aikatore/recvx-enhanced-port` | No game data is included. |
| Resogun | game package (PKG) | `rcostanza/resogun-recomp` | 🚨 No game files are included 🚨 |
| Ridge Racer 6 | Xbox 360 game dump | `Sirhalo23/RidgeRacer6-Recompilation` | - Your own Ridge Racer 6 (USA) disc image |
| Ridge Racer V | disc image (ISO/CHD) | `danisandoval/fukami` | Game Ridge Racer V (USA) as a CHD file (or a .cue / .bin pair) made from your own disc. |
| Road Rash | game data files | `speedydevil007/road-sdl2-rash` | This is a "bring your own game" port: no game files are included. |
| Robotron 64 | ROM dump | `MGZeroes/Robotron64Recompiled` | You need your own Robotron 64 (USA) ROM, whichever way you play. |
| Rockstar Games Presents Table Tennis | game data files | `Mabec-games/Table-Tennis-Rockstar-Linux` | Bring your own Xbox 360 disc image and play with native Linux execution, |
| Rude Breaker | game data files | `shmupsbr/rude-breaker` | You must supply these files from your own legal copy of the game. |
| Ryu ga Gotoku Kenzan! | disc image (ISO/CHD) | `IvanBarbosaFilho/Yakuza-Kenzan-Recomp` | game's recompiled code) but no game data : models, textures, sound, video and text all come from your own |
| Saints Row | disc image (ISO/CHD) | `Ken5998/saints-reborn-arm64` | You need your own Saints Row disc image (Xbox 360), and the handheld needs |
| Saints Row | Xbox 360 game dump | `whompay/SaintsReborn` | Dump your own disc. |
| Sakura Wars | game package (PKG) | `HekamiAeon/Sakura-Wars-PS4RT` | No game files, firmware, PKGs, decryption keys, or saves are supplied. |
| Sakura Wars: So Long, My Love | disc image (ISO/CHD) | `dea7hsmiless/Sakura-Wars-So-Long-My-Love-Rebloom` | Bring your own discs. |
| Screamer | game data files | `akitaonrails/rea-screamer-trilogy` | This project contains no game files: you need your own copy of the games. |
| SEAL Team | game data files | `PlasticCog/SealTeam-Source-Port` | You need your own copy of the original game. |
| Secret of Evermore | ROM dump | `PoultryTumor/Evertopia` | Recompiled game C sources are generated locally on your machine from your own verified ROM dump. |
| SEGA Rally 3 | ROM dump | `akitaonrails/rea-teknoparrot-sega-series` | This project contains no game files: you need your own dumps. |
| Sega Rally Revo | game data files | `akitaonrails/rea-sega-rally-revo` | This project contains no game files: you need your own copy of the game. |
| SegaSonic the Hedgehog | ROM dump | `cheviman/segasonic-port` | n64decomp/sm64, you bring your own ROM set: the first time the game |
| Serious Sam: Next Encounter | disc image (ISO/CHD) | `SashexSRB/SSNE-Native` | Tests tests/ Synthetic discs and a recompiled-CPU test (no game data needed) |
| Sexy Parodius | disc image (ISO/CHD) | `NJH-1001/SexyParoRecomp` | You supply your own matching disc dump and generate the |
| Shadow Fight 2 | game dump, keys and firmware | `bipinkrish/sf2recomp` | Bring your own game files. |
| Shadow Fighter | disk image | `sanviler/RadiantFighter` | To play you need your own copy of Shadow Fighter (see Game files). |
| Shadow the Hedgehog | disc image (ISO/CHD) | `FoxWorkshop/ShadowRecomp` | You must provide the files from your own legally acquired copy of the game to install or build Shadow Recompiled. |
| Shadow the Hedgehog | disc image (ISO/CHD) | `FlyinRabit205/STH-Recompiled` | You need your own copy of the game (a disc image made from |
| Shadow Tower | disc image (ISO/CHD) | `JFryy/reshadowtower` | You need your own Shadow Tower (USA), SLUS-00863 BIN/CUE dump. |
| Sheep, Dog 'n' Wolf | game data files | `SDW-Community/Sheep-Dog-n-Wolf-Rewooled` | - You need to provide your own files from the original game version, this project does not include any assets |
| Shin Kidō Senki Gundam Wing: Endless Duel | ROM dump | `TechnicallyComputers/GundamWingEndlessDuelSNESRecomp` | The ROM does not have to live in the repository — keeping it on your own |
| Shinobi III: Return of the Ninja Master | game data files | `krazyjakee/ninja-master` | Have your own compatible ROM ready. |
| Shinobido 2: Revenge of Zen | disc image (ISO/CHD) | `vita-recomps/utakata` | You bring your own dump; everything |
| Silhouette Mirage | disc image (ISO/CHD) | `ijezabella/silhouette-mirage-recomp` | Game disc images are not included. |
| SimCity | ROM dump | `kandowontu2/UrbanRecomp` | supply your own legally obtained copy of the US cartridge. |
| Skate 2 | Xbox 360 game dump | `skate6743/skate2-rust-port` | - Your own copy of retail Skate 2 for Xbox 360 , extracted to a folder: the one that holds |
| Skies of Arcadia Legends | disc image (ISO/CHD) | `ogdanimal/SkiesOfArcadiaLegends-Recomp` | You need your own copy of the disc. |
| Skylanders: Spyro's Adventure | Xbox 360 game dump | `Starkka15/skylanders-sa-pc` | of Power, dumps of your own toys, or both. |
| Skylanders: Spyro's Adventure | Xbox 360 game dump | `tsapZ/SkylandersCoreOfLight` | No game data comes with it; the launcher takes it from your own Xbox 360 discs. |
| Slave Zero | game data files | `miibrito92/slave-zero-modern` | No game files are included: you need your own copy of the game. |
| Sly Cooper and the Thievius Raccoonus | disc image (ISO/CHD) | `FridiNaTor1/SafeHouse` | You must own the games and use your own disc images. |
| Soldier of Fortune: Platinum Edition | game data files | `sidreshot/openMERC` | Only the game data ( .pak ) of a legally owned copy is used. |
| Sonic 3 & Knuckles | game data files | `mstan/Sonic3AndKnucklesRecomp` | Sonic 1 stages Your own supported Sonic 1 ROM |
| Sonic Colors | disc image (ISO/CHD) | `VoltTMC/SonicColorsRecomp` | The launcher installs from your own disc image (ISO / RVZ / WIA / WBFS). |
| Sonic Free Riders | Xbox 360 game dump | `YuutaTsubasa/Free-Riders-Recompiled` | comes from your own disc image. |
| Sonic Riders | disc image (ISO/CHD) | `teclilla18/sonic-riders-recomp` | your own disc image of Sonic Riders (USA), made from a disc you own. |
| Sonic the Hedgehog (2006) | Xbox 360 game dump | `sonicnext-dev/MarathonRecomp` | You must provide the files from your own legally acquired copy of the game to install or build Marathon Recompiled. |
| Sonic the HellFire Saga | game data files | `thebradshaw/hellfire-saga-pc` | No game data is in this repository or its downloads. |
| Soul Sacrifice Delta | game data files | `vita-recomps/ss-delta` | You bring your own dump; everything |
| SoulCalibur | disc image (ISO/CHD) | `enrique363/voldorium` | PC from your own disc. |
| Space Station Silicon Valley | ROM dump | `ThreeToucansInATrenchcoat/SpaceStationSiliconValley-PCPort` | Supply your own supported Space Station Silicon Valley (USA) 1.0 big-endian .z64 ROM. |
| Spider-Man 2 | disc image (ISO/CHD) | `JohnSwingMods/sm2-enhanced` | No game files are included. |
| Spider-Man: Edge of Time | Xbox 360 game dump | `goliathret/EdgeOfTimeRecomp` | You must provide the files from your own legally acquired copy of the game to install or build EdgeOfTimeRecompiled. |
| Spikeout: Final Edition | ROM dump | `tastyrepublic/spikeout-recomp` | No game files are included: no ROMs and nothing made from them. |
| Spy vs. Spy III: Arctic Antics | game data files | `LyndonBlack/antics` | No game files are included, here or |
| Spyro the Dragon | disc image (ISO/CHD) | `tyscorp/openpete` | 4.7) for its decompilation and a disc image of your own copy of the |
| SSX | Xbox 360 game dump | `AmarilloNL/ssx-recomp` | You need your own copy of SSX (USA) for Xbox 360 , dumped from your own disc to an ISO. |
| SSX | Xbox 360 game dump | `MnkyArts/ProjectAvalanche` | your own dumps. |
| SSX 3 | disc image (ISO/CHD) | `bertibertig/SSX3-Recomp` | No game data is included – not in this repository and not in the releases. |
| Star Fox | game dump, keys and firmware | `SerenityG4K/SpaceAnimalsRecomp` | No game files are included. |
| Star Ocean: Integrity and Faithlessness | game package (PKG) | `HekamiAeon/Star-Ocean-Integrity-and-Faithlessness-PS4RT` | No game files, firmware, PKGs, decryption keys, or saves are supplied. |
| Star Trek: Elite Force II | game data files | `imjustadudegamer/Provenance-Elite-Force-II-decomp-Android-linux` | no game data is included , and the DLL that ships with the game is used only |
| Star Trek: Voyager - Elite Force | game data files | `imjustadudegamer/VoyagerSP-Android` | No game data is included. |
| Star Wars Jedi Knight: Jedi Academy | game data files | `taysta/TaystJK` | You need a copy of Jedi Academy and its retail base/assets0.pk3 through base/assets3.pk3 files. |
| Star Wars: Rebellion | game data files | `Open-SWR/Open-SWR` | You need your own copy of the original game. |
| Star Wars: Rogue Squadron II – Rogue Leader | disc image (ISO/CHD) | `gminustwo/red_two` | No game data is included : you need your own disc |
| StarTropics | ROM dump | `jsp244/startropics-recomp` | keeps everything derived from the ROM on your own machine. |
| Street Fighter Alpha 2 | ROM dump | `tmcleroy/cps2recomp` | No game files are included. |
| Street Fighter Alpha 3 | disc image (ISO/CHD) | `irnutsmurt/Street-Alpha-3-Dreamcast-Recomp` | setup reads the disc image you made from your own disc, verifies it, |
| Street Fighter Alpha 3 MAX | disc image (ISO/CHD) | `theweathervane/a3mx` | No game is included: you build it from your own disc. |
| Street Fighter III: 3rd Strike [3SXW] | ROM dump | `tmcleroy/sf3comp` | No game files are included. |
| Street Fighter III: 3rd Strike Online Edition | Xbox 360 game dump | `updeshxp/SF3TSOEReborn` | Place your legally dumped XBLA package into the current directory, then extract it into assets/ : |
| Stunt Race FX | ROM dump | `jeff-strutb/stuntracefx` | build starts from your own copy of the cartridge. |
| Stunts | game data files | `mr-finster/stunts-hd` | No game files are included or hosted. |
| Super Hang-On | ROM dump | `chaotix359/Super-Hang-On-Ultimate` | You must supply your own game data. |
| Super Mario All-Stars | ROM dump | `Darhkfox/SuperMarioAllStars` | It contains no game data: it runs from your own ROM |
| Super Mario All-Stars | ROM dump | `TanookiStudios/SuperMarioAllStarsRecomp` | It contains no game data: you supply your own. |
| Super Mario Bros. Wonder | game dump, keys and firmware | `vfjoo888/SuperWonders` | You must provide your own legally obtained extracted game data. |
| Super Mario Land 2: 6 Golden Coins | ROM dump | `patricksmill/sml2-rs` | - Bring your own Super Mario Land 2: 6 Golden Coins (UE v1.0) dump. |
| Super Mario Odyssey | game dump, keys and firmware | `rwwo8/OdysseyRecomp` | No game files, game code, assets or fonts are included in this repository or its releases, and |
| Super Mario Odyssey | game dump, keys and firmware | `dos-ise/power-moon-recomp-k10` | No game files, game code, assets or fonts are included in this repository or its releases, and |
| Super Mario Odyssey | game dump, keys and firmware | `Simon3Sarkis/super-odyssey-pc-recomp` | No game files, game code, assets or fonts are included in this |
| Super Mario Odyssey | game dump, keys and firmware | `yngvifreyr1810/PowerfulMoon` | No game files, game code, assets or fonts are included in this |
| Super Mario RPG | game dump, keys and firmware | `Nit3H8wk/smrpg-recompiled-linux` | No game data is included. |
| Super Mario Sunshine | disc image (ISO/CHD) | `chasem-dev/sms-launcher` | Bring your own ROM is required. |
| Super Paper Mario | disc image (ISO/CHD) | `josiahg2502-glitch/NewSuperPaperBros` | No game data is included : the game's files are read from your own copy of the game. |
| Super Robot Taisen 64 | ROM dump | `dyzz/srw64-recomp` | Put your own Japanese Rev 0 ROM in the repository root as |
| Super Smash Bros. Brawl | disc image (ISO/CHD) | `josiahg2502-glitch/BrawlRecompiled` | No game data is included : the game's files are read from your own copy of the game. |
| Super Smash Bros. Melee | game data files | `Mwrnk/desktop-melee` | No game data is included. |
| Super Smash Bros. Melee | disc image (ISO/CHD) | `jonrosner/melee-native` | Game assets and disc images are not included or downloaded by the project. |
| Super Smash Bros. Ultimate | game dump, keys and firmware | `OpenSmash-Ultimate/OpenSmash-Ultimate` | OpenSmash's source-only tests use made-up data and need no game files. |
| Super Stardust Ultra VR | game package (PKG) | `rcostanza/Super-Stardust-Ultra-VR-PC` | 🚨 No game files are included 🚨 |
| Tail Concerto | disc image (ISO/CHD) | `alexbeavs-ps1-ports/tail-concerto-recomp` | You supply your own SLUS-00660 disc image |
| Tecmo's Deception: Invitation to Darkness | disc image (ISO/CHD) | `dannyowelch/deception-recomp` | No game data, BIOS, or assets are included. |
| Teenage Mutant Ninja Turtles | ROM dump | `naparuba-retro/tmnt-recomp` | The ROM is not included. |
| Tekken Tag Tournament 2 Wii U Edition | game dump | `Petexy/Golden-Fist-Launcher` | No game files are included. |
| Test Drive Unlimited | game data files | `opentestdriveunlimited/OpenTestDriveUnlimited` | This project is not a replacement for the game (you still need to own a legal copy); and does not provide any game assets! |
| Tetrisphere | ROM dump | `djultra64/Blocksphere` | - Your own Tetrisphere US NTPE revision 0 ROM. |
| The Bigs 2 | Xbox 360 game dump | `mdomangue26/The-Bigs-2-Recompiled` | No game files are included. |
| The Elder Scrolls: Arena | game data files | `afritz1/OpenTESArena` | No game assets are distributed. |
| The House of the Dead | ROM dump | `TawhidI-602/The-House-of-the-Dead-ReWrithe` | No game data is included : you need your own, |
| The House of the Dead III | ROM dump | `CrownParkComputing/Chihiro-XBERecomp` | Game files are imported locally from the supported original archive and are not included in this repository or its downloads. |
| The Legend of Zelda: A Link Between Worlds | ROM dump | `PaceTea/world-across` | To build and run it you need your own decrypted dump |
| The Legend of Zelda: A Link to the Past | ROM dump | `drizztdourden08/relic-of-the-past` | On first run you point it at your own ROM; the app extracts the assets it |
| The Legend of Zelda: A Link to the Past | ROM dump | `mstan/ZeldaAlttPSNESRecomp` | The ROM is never redistributed — you supply your own legally-dumped |
| The Legend of Zelda: Breath of the Wild | game dump, keys and firmware | `Revivedx/SavageWindRecomp` | No game files are included. |
| The Legend of Zelda: Echoes of Wisdom | game dump, keys and firmware | `patrickksmdev/EoWRecomp` | No game files are included. |
| The Legend of Zelda: Link's Awakening | game dump, keys and firmware | `peiikai/LASRecomp` | No game files are included. |
| The Legend of Zelda: Majora's Mask 3D | ROM dump | `OTPR26/ReMasked` | Select your own Majora’s Mask 3D USA Rev 1 / v1.1 ROM during setup. |
| The Legend of Zelda: Ocarina of Time | game dump, keys and firmware | `tangerineturtle1/NX2navi` | No game files are included. |
| The Legend of Zelda: Ocarina of Time | game dump, keys and firmware | `Unkn0wnAli4n/TOoT-R` | legally obtained dump of the game, on your machine. |
| The Legend of Zelda: Ocarina of Time 3D | ROM dump | `OTPR26/Ocarina-ReTuned` | Supply your own legally obtained, supported decrypted USA or European ROM in .3ds or .cci format. |
| The Legend of Zelda: Oracle of Ages | ROM dump | `kirby-letsgo/oracles-decomp` | You supply your own USA or European ROM for each game you want to play. |
| The Legend of Zelda: Tears of the Kingdom | game dump, keys and firmware | `kuraeow/ultratears` | No game files are included. |
| The Legend of Zelda: Tears of the Kingdom | game dump, keys and firmware | `daniel-madrid-07/weeping-of-the-empire` | No game files are included, and none are ever shared. |
| The Legend of Zelda: The Adventure of Link | ROM dump | `troyedwardsjr/z2rs` | You bring your own ROM. |
| The Legend of Zelda: The Wind Waker | disc image (ISO/CHD) | `chrissotraidis/bluewake` | Bring your own disc. |
| The Legend of Zelda: The Wind Waker HD | game dump | `ZeldaWWHDRecomp/ZeldaWWHDRecomp` | You also need, from your own console and disc: |
| The Legend of Zelda: Twilight Princess | disc image (ISO/CHD) | `JoeyAW/TPVR` | You must dump your own copy of the game. |
| The Lord of the Rings: The Two Towers | disc image (ISO/CHD) | `Gumpolas/TooTawersRecomp` | No game data is included. |
| The Lost Vikings | game data files | `akaWolf/LostVikings` | scripts and their inputs from the repo — no game data, no console |
| The Maw | Xbox 360 game dump | `thefixinhixon/TheMawRecomp` | No game data is included in this repository or its releases. |
| The Order: 1886 | game package (PKG) | `JulioCacko/The-Order-1886_pc` | No game files are included. |
| The Order: 1886 | game package (PKG) | `DivinusX/a-port-of-the-order-1886-thats-actually-alive` | No game files, firmware or saves are included. |
| The Settlers | game data files | `Pyrdacor/freeserf.net` | The game data is not included. |
| The Simpsons Wrestling | disc image (ISO/CHD) | `TekRantGaming/simpsons-wrestling-recompiled` | - Bring your own disc : pick the .cue file of your disc image, or drop it onto the window |
| The Simpsons: Hit & Run | game data files | `zeropaulsy/hit-and-run-linux` | No game data is included. |
| The Sims | disc image (ISO/CHD) | `abilliontokens/sims1-recomp` | Bring your own disc. |
| The Sims 2 | disc image (ISO/CHD) | `abilliontokens/sims2-recomp` | Bring your own disc. |
| The World Is Not Enough (PS1) | disc image (ISO/CHD) | `CipherNovaa/twine-pc` | The decompiled game code is the work of the game's original authors and remains their property; it is shared for preservation and interoperability, and no game data or assets ar… |
| The X-Files Game | game data files | `Asterber/shiloh` | No game data is included. |
| Theatrhythm Final Bar Line | game package (PKG) | `YAPhoa/theatrhythm-fbl-pc` | No game files are included: you need a decrypted |
| Theme Park World | game data files | `ThemeParkWorldDecomp/tpw-port` | - Your own disc: |
| Time Gate: Knight's Chase | game data files | `nayo186/TimeGateClassicReborn` | The game's pictures can be replaced by your own, without changing any game file: everything goes into UserData\TimeGate , and removing your files brings back the originals. |
| TimeSplitters 2 | disc image (ISO/CHD) | `phobos665/split2-recomp` | Your own disc or folder is never |
| TimeSplitters: Future Perfect | disc image (ISO/CHD) | `TheDoffman/timesplitters-future-perfect-pc` | You must supply your own supported game files. |
| Tobal 2 | disc image (ISO/CHD) | `MatheusLeffa/Tobal2Recomp` | No game data is included. |
| Tokyo Mirage Sessions #FE Encore | game dump, keys and firmware | `godofknife/TMSRecomp` | No game files are included. |
| Tomb Raider | game package (PKG) | `drakenabarion/tombraider_pc` | No game files are included. |
| Tomodachi Life: Living The Dream | game dump, keys and firmware | `RussoPhone/tomodachi-ltd-recomp` | This project is not affiliated with Nintendo, does not distribute any game files, and does not help anyone obtain games or keys any other way. |
| Tony Hawk's Project 8 | disc image (ISO/CHD) | `MaxLeiter/project-8-plus` | You provide your own copy of Project 8 and RPCS3 (which is used to decrypt the ROM at setup). |
| Tony Hawk's Underground | disc image (ISO/CHD) | `cdleveille/thug-pc-port` | - Your own Tony Hawk's Underground (USA) Xbox disc image . |
| Top Gear | ROM dump | `thebradshaw/topgear-pc` | You need your own ROM. |
| Top Gear 2 | game data files | `vittau/top-gear-2-genesis-pc` | You supply your own cartridge dump: no ROM is |
| Top Spin 4 | Xbox 360 game dump | `Mabec-games/Top-Spin-4-Launcher` | 54540859 ); no game files are included. |
| Total Annihilation | game data files | `open-annihilation/open-annihilation` | No game data is included. |
| Total Annihilation: Kingdoms | game data files | `OpenKingdoms/OpenKingdoms` | - Play in the browser with your own game files and nothing to install. |
| Toy Story 2: Buzz Lightyear to the Rescue! | disc image (ISO/CHD) | `PeriBluGaming/ToyStory2Recomp` | Game data is read from your own disc image. |
| Transformers | disc image (ISO/CHD) | `kayliox/transformers-armada-recomp` | This project is not affiliated with Hasbro, Atari or Melbourne House, and it contains no game files: you need your own disc. |
| Transformers | disc image (ISO/CHD) | `kadraa-png/transformers-ps2-linux` | No game code or data is included: you need your own disc. |
| Tsukihime -A piece of blue glass moon- | game package (PKG) | `Take00C/Tsukihime-Native-PC-Port` | This program contains no game data and does not provide game files or links to sources of them. |
| Ultima Online | game data files | `ClassicUO/ClassicUO` | This project does not distribute any copyrighted game assets. |
| Ultima Underworld: The Stygian Abyss | game data files | `PQMarine/UnderworldRevisited` | You need your own copy of the games - from GOG.com, Steam or the EA app , which carry the same game files; other |
| Um Jammer Lammy | disc image (ISO/CHD) | `mstan/UmJammerLammyRecomp` | Use your own US SCUS-94448 disc image , with its .cue and corresponding .bin together. |
| Umineko no Naku Koro ni Saku ~Nekobako to Musou no Koukyoukyoku~ | game dump, keys and firmware | `DCNick3/shin` | It does not contain copyrighted game data, so you can't play the game if you didn't buy it. |
| Uncharted: The Nathan Drake Collection | game package (PKG) | `RedVorteX-TV/Uncharted-arm` | No game files are included or provided. |
| Unicorn Overlord | game package (PKG) | `hachi23/unicorn_overlord_pc` | No game files are included. |
| Urban Chaos | game data files | `UltimaBeaR/OpenChaos` | - Game assets: property of the rights holder — not included , bring your own from a legal copy |
| Urban Chaos: Riot Response | disc image (ISO/CHD) | `linkssy2/UrbanChaosRiotResponseBurnerEdition` | Supply your own supported Xbox disc. |
| Urban Reign | disc image (ISO/CHD) | `thiagordsfx/urban-reign-recomp` | No game content is distributed. |
| Valkyria Revolution | game package (PKG) | `HekamiAeon/valkyria-revolution-ps4rt` | No game files, firmware, PKGs, decryption keys, or saves are supplied. |
| Vette! | game data files | `PlasticCog/Vette2026` | To play, copy the files from your own copy of |
| Virtua Fighter | ROM dump | `mr-finster/vf1-recomp` | No game files are included: no ROMs and nothing made from them. |
| Virtua Fighter 2 | ROM dump | `mr-finster/vf2-recomp` | the NDK, needs Android 8.0 or newer and your own vf2.zip (no game files are included), and is not |
| Virtua Fighter 3 | ROM dump | `mr-finster/vf3-recomp` | No game files are included: no ROMs and nothing made from them. |
| Virtua NBA | disc image (ISO/CHD) | `PocketLucho/Virtua-NBA---Recompilation` | The recompiled code is generated on your PC from your own ROM (see below). |
| Virtua Tennis | ROM dump | `PocketLucho/Virtua-Tennis---Recompilation` | Your own cartridge romsets (MAME naming), one or both: |
| Wangan Midnight Maximum Tune 6RR | ROM dump | `akitaonrails/rea-teknoparrot-wangan-series` | This project contains no game files and downloads none: you need your own |
| War of the Monsters | disc image (ISO/CHD) | `yanm1103/War_of_the_Monsters_recomp` | The rules in CLAUDE.md apply to humans too: no game files or game assembly in the repo, issues or PRs (mods in mods/ are the exception: MODS.md), and the ROM must keep matching … |
| Wario Blast Featuring Bomberman! | ROM dump | `gnome41/WarioBlast-SGB` | Supply your own dump with --sgb-bios FILE , or put it next to the |
| Wario Land 4 | ROM dump | `BioRhythmicStudios/warioland4` | Bring your own ROM |
| WarioWare: Twisted! | ROM dump | `mstan/WarioWareTwistedRecomp` | own legally obtained dumps. |
| Warriors of the Eternal Sun | game data files | `gabbycat4/WarriorsOfTheEternalSunRecomp` | You need your own Warriors of the Eternal Sun ROM (which one). |
| Whiplash | disc image (ISO/CHD) | `devall96/Unchained` | No game files are included, and none ever will be : not in the code, the releases, the issues or the wiki. |
| Whiplash | game data files | `FatalDecomp/ROLLER` | import an image of a legally owned retail disc for the full game. |
| Wild 9 | disc image (ISO/CHD) | `plinkr/Wild9Recomp` | Building requires your own disc image to generate the recompiled C code. |
| Wing Commander | game data files | `neuromancer/wc1-re` | your own ROM files under MT-32 ROMs… . |
| Wing Commander II | game data files | `neuromancer/wc2-re` | Put your own control and PCM ROM files in a folder, |
| WipEout Omega Collection | game package (PKG) | `AbdelmoumenDeghbouche/wipeout_pc` | No game files are included. |
| WITCH ON THE HOLY NIGHT | game dump, keys and firmware | `AuroraWright/knife` | knife needs the game data from your own copy of the game: |
| Woody Woodpecker: Escape from Buzz Buzzard Park | game data files | `jjmhalew/WoodyRE` | It runs the original game data from your own CD : no game files are |
| Wreckless: The Yakuza Missions | disc image (ISO/CHD) | `AntAir267/wreckless-recomp` | Built by hand, you need your own disc too: Wreckless - The Yakuza |
| WWE 2K14 | Xbox 360 game dump | `PromethenDev/wwe2k14-recomp` | No game files are included in this download. |
| xbased | disc image (ISO/CHD) | `crazyriddler/xbased` | SSE4.1, and your own game images (ISO / XISO) dumped from discs you own. |
| Xenoblade Chronicles 2 | game dump, keys and firmware | `AksharDP/xc2-recomp` | No game files are included. |
| Xenoblade Chronicles 3 | game dump, keys and firmware | `jmars125/xc3-recomp` | No game files are included. |
| Xenoblade Chronicles X: Definitive Edition | game dump, keys and firmware | `jmars125/xcx-recomp` | No game files are included. |
| Xenoblade Chronicles: Definitive Edition | game dump, keys and firmware | `brendonbusker/Monado-II` | No game files, keys or firmware are provided. |
| Xenogears | disc image (ISO/CHD) | `Blizz127/xenogears-decomp-port` | You need your own disc. |
| Xenogears | disc image (ISO/CHD) | `OpokXeno/xenogears-recomp` | To use the retail backend, select your legally obtained matching SCPH1001.BIN (a 512 KB file dumped from your own console) via Settings → System → Browse. |
| Xenogears | disc image (ISO/CHD) | `EtherAura/xenogears-pc` | Bring your own US or Japanese PlayStation disc images. |
| Xenogears | disc image (ISO/CHD) | `brianblakely/xenogears-ex-machina` | Windows · macOS · Linux · Steam Deck · Android · Meta Quest · PC VR · Bring your own discs |
| Yakuza | disc image (ISO/CHD) | `IvanBarbosaFilho/Yakuza-Pc-Port` | No game content is distributed. |
| Yakuza 2 | disc image (ISO/CHD) | `IvanBarbosaFilho/Yakuza-2---PC-Port` | No game content is distributed. |
| Yo-kai Watch | ROM dump | `watchmakerers/clockwork` | from your Blasters dump, or your own menu-music.wav in the data folder). |
| Yo-kai Watch 4 | game dump, keys and firmware | `ILFforever/YW4Recomp` | You need files from your own copy of |
| Yu-Gi-Oh! Forbidden Memories | disc image (ISO/CHD) | `Unchiga/YuGiOhForbiddenMemoriesRecomp` | Bring your own disc. |
| Yu-Gi-Oh! Forbidden Memories | disc image (ISO/CHD) | `krystalgamer/Yu-Gi-Oh-Forbidden-Memories-Recompiled` | Bring your own disc image; no game data is |
| Z | game data files | `retro-gaming-tools/z-rust` | No game data is included. |
| Zombies Ate My Neighbors | ROM dump | `moshferatu/zombies-ate-my-neighbors-pc-port` | No game data is included. |
| Zone of the Enders | disc image (ISO/CHD) | `omegakatana92/ZOE-Recompiled` | - Your own retail USA disc image of Zone of the Enders as an .iso with 2048-byte sectors (the undub release |
| Zoo Tycoon 2: Ultimate Collection | game data files | `overyonder/openzt2` | You'll need your own Zoo Tycoon 2 Ultimate Collection game files to play. |

## No explicit statement (450)

No setup slot, and the README does not state a game-media requirement. These entries
may still need one; only a per-project check can tell, so no note is asserted.

- 3ds (`qcat_16d35a44-9d70-478a-b519-c4f8c0ab0ec7`)
- 50 Cent: Bulletproof (`qcat_2458eeb9-1e68-4e20-af61-241fdbc493be`)
- 99Managers Futsal Edition (`qcat_e8f23cb2-69a8-4ff3-9387-e27a80e49e79`)
- AAAAXY (`qcat_bb721a10-2df6-4eed-a2e4-ee85eb8c51cd`)
- Adventure Game Studio (`qcat_d4a204c9-a3fa-46cb-803e-a7c658275d9d`)
- Aliens vs Predator Classic (`qcat_ea0044cb-bbf7-43cf-881e-531b652dc03a`)
- Alley Cat (`qcat_7c63a5ee-af45-4a4e-801b-a3e40bb9c881`)
- Ambermoon (`qcat_5cb9bd13-7ec5-468a-9230-b7eea54c76e8`)
- AMC Squad (`qcat_17825730-659c-4dd2-a6ed-6d27b5281a80`)
- Amnesia: A Machine For Pigs (`qcat_965624b7-4890-4155-a73f-070216726cdd`)
- Aquaria (`qcat_2017df13-7366-4372-a89e-9a25caeedd77`)
- Armagetron Advanced (`qcat_3f9b4bd5-25de-43d7-ac03-eccc82c3599e`)
- Artemis Spaceship Bridge Simulator (`qcat_3bb6e5b6-0b3d-43e2-ada7-2e51f9524cc7`)
- Arx Fatalis (`qcat_472fcad6-c2fe-4486-a195-077d185638d7`)
- Asura's Wrath (`qcat_b016c914-133b-4f1f-af59-3838fd0d85af`)
- Asura's Wrath (`qcat_235890b5-9929-486e-82a3-aacb49f877fe`)
- Atlantis: The Lost Tales (`qcat_6b8c37f3-a9cc-486c-9ea3-9b6f35b88617`)
- Atomic Bomberman (`qcat_7ddb7bb4-0d72-4d59-9004-1634680a846e`)
- AzaharPlus (`qcat_a367e8ee-bae8-4690-a12e-9783254d5ac2`)
- Band BoomBox (`qcat_198c77a8-e799-4504-b706-9a16bf5f75b5`)
- Barkley 2 (`qcat_8a24bc1f-ee5c-44d5-8797-902bf3719599`)
- Battle Stadium D.O.N (`qcat_d6a77e68-ef02-4412-87b0-775638e09a68`)
- Bedlam 2: Absolute Bedlam (`qcat_d3849f23-b878-4a91-9e56-abdc8a293cb6`)
- Billy Frontier (`qcat_a8acd36e-22de-48f3-a56b-018cd732f61a`)
- BiPlanes (`qcat_a0d2691f-3202-4e45-a9ed-010674283aad`)
- Bitburner (`qcat_658d00e1-a6b4-48b8-b6a2-706e461c4c4b`)
- BizHawk (`qcat_22904e74-ec34-42b6-b9ed-a919fa60cefe`)
- Blake Stone: Aliens of Gold (`qcat_7bd2e7d1-df3c-4631-af96-4529f701dd75`)
- Blast Corps (`qcat_7f1f2e88-e58a-4dbd-861e-c08f00652e28`)
- BombSquad (`qcat_8ae6fc9b-e691-4eb5-91af-694d4412c1d6`)
- BOOM (`qcat_b99a23ef-588a-4ca6-893d-271e6f1783f4`)
- Brogue (`qcat_9a97b6a7-6921-4452-9059-e229c8cd99f9`)
- bsnes (`qcat_f4b1cbf4-44be-432c-bfc7-223b3af05b44`)
- Bugdom (`qcat_4794840d-b188-452d-9afd-ee49f90e73a0`)
- Bugdom 2 (`qcat_2ba85dd3-3029-4cfc-a13f-13980e319760`)
- Burntime (`qcat_807f24cf-2e02-4239-99cb-b2ccd18d7047`)
- Buzz Aldrin's Race into Space (`qcat_abe6cf78-a957-493c-acb6-3f3515444a09`)
- C-Dogs (`qcat_cc736322-e7b9-4709-ae6b-1cafdc2d4697`)
- Caesar II (`qcat_ef664442-ee02-441d-ad7d-49de2fc88f68`)
- Call of Duty: Black Ops III (`qcat_4b9be593-a7da-4118-8c8c-5ef05d8818d1`)
- Cameo (`qcat_ed672465-9007-4739-8391-b7f2f24f202a`)
- Candy Crisis (`qcat_b63351b7-066b-459f-a5a7-e29f9163173f`)
- Carmageddon (`qcat_88656a6a-bfe2-4f50-839a-8e882cb9ed86`)
- Cataclysm: Bright Nights (`qcat_50b5166d-0d05-4bd0-ac00-36f608568052`)
- Cataclysm: Dark Days Ahead (`qcat_be0d1c84-75ca-4528-abc3-88ce2766ba04`)
- Cataclysm: Dark Days Ahead (`qcat_4f66f7b6-fb2c-4a3f-8183-6d479c68bd4b`)
- Cataclysm: Dark Days Ahead (`qcat_4d901c67-e3ab-41af-821e-0242a4367345`)
- Cataclysm: The Last Generation (`qcat_21c55271-ebec-4ca3-832e-7a59a7c7b748`)
- Catherine: Full Body (`qcat_7c4415e1-3393-4fd1-8aa0-946989c68842`)
- Catherine: Full Body (`qcat_8419b79f-2422-41a7-b528-d556d5f4a47f`)
- Cave Story (`qcat_946a441e-2fb8-4e41-b422-ff3b5bddc095`)
- Cave Story (`qcat_764f5850-deac-4511-b645-4bfcc82fcdc2`)
- Celeste 64: Fragments of the Mountain (`qcat_991cb668-7db5-46ad-8d89-be4b0e107ec0`)
- Cemu (`qcat_bd200bd5-9f77-445d-b76b-99e3f94e7652`)
- Clone Wars (`qcat_c04c549b-2243-45b5-ab21-3c33155ee3e4`)
- Clonk Rage (`qcat_6cfce511-7df5-47e5-a13c-e3ebcfc58d68`)
- Colditz Escape (`qcat_a2de6bb9-50b3-4c6e-b44d-ee039e150ecc`)
- Colin McRae Rally (`qcat_745493d1-ee87-492f-9f5b-06d8df037514`)
- Colin McRae Rally 2.0 (`qcat_31b8bdc0-98e1-4732-a211-64825aa8ba13`)
- Colossal Cave Adventure (`qcat_97a68479-2c87-4225-a59d-068e86090a98`)
- Combined Arms (`qcat_2598563c-4971-4646-8a10-d5a2ce15617a`)
- Command & Conquer: Red Alert (`qcat_5dc886c7-3859-4a66-abde-6585b73a3338`)
- Command & Conquer: Red Alert 2 (`qcat_2c6743f0-c042-489f-8588-58a6486354ca`)
- Command & Conquer: Red Alert 2 (`qcat_6e97ddb7-d4b6-4ebc-aa88-ccd6ace67226`)
- Command & Conquer: Red Alert 2 (`qcat_44ea1dc4-48ff-481e-be7b-54bdb88bb67c`)
- Command & Conquer: Red Alert 2 (`qcat_e3055a96-551d-4357-8aeb-f79fb70af923`)
- Command & Conquer: Yuri's Revenge (`qcat_92e69d93-edbe-4ecb-860f-7c2df98ca427`)
- Command & Conquer™ Remastered Collection (`qcat_1d892295-c903-45d2-933b-2977a5dc6c36`)
- Command and Conquer: Sole Survivor (`qcat_3cd4459b-5cfc-472e-b507-673d37757026`)
- Commander Keen (`qcat_098a7972-3a33-4b7e-aeba-e62ada68d6ef`)
- Conker: Live & Reloaded (`qcat_57e425ad-5b6b-449d-a92d-d833a2c6fbb3`)
- Cortex Command (`qcat_846930af-d089-4b84-ac1d-42b1c3912972`)
- Counter-Strike: Football (`qcat_7c61ba97-1b71-4805-96b7-98747dbbfa43`)
- Cow's Revenge (`qcat_a9909d51-f4d7-4c37-ad2d-c8a393ec9dd6`)
- Crash Bandicoot (`qcat_e06d01f6-41e7-411e-8141-7da240fa9705`)
- Crash Bandicoot: The Wrath of Cortex (`qcat_6ec43f14-101e-4963-81b1-fe6c0531e50a`)
- Cro-Mag Rally (`qcat_46db5d2e-aad0-4741-9ced-c7ce93b3f0d4`)
- Crusade in Europe (`qcat_2418604a-3908-4b95-8a22-7b192aff6d50`)
- crystallized nexus (`qcat_a621b997-5002-451f-a82d-4fd43da72e1f`)
- Cubyz (`qcat_9165934d-a55f-41bc-a5cf-3c4bff43da7c`)
- Cytopia (`qcat_691c88ee-a98a-43e6-84e4-294c9d8bc68e`)
- D/Generation (`qcat_77c0594d-49ec-4c3c-9ee1-359c13a104ed`)
- Dark Reign (`qcat_fc3053f0-2ea7-452a-ab7b-174a13b88adf`)
- Darklands (`qcat_161562d3-7a6c-4f16-91de-f3615ff18add`)
- Dead or Alive Xtreme 3 Fortune (`qcat_711bd3b6-9bc9-4781-a0bf-22226219f2c2`)
- Dead or Alive Xtreme 3 Scarlet (`qcat_14fc1568-b3dd-4cac-90e5-0c6833f857c0`)
- Dead or Alive: Xtreme Beach Volleyball (`qcat_445608c4-6f47-45a5-825c-9c44b71bb113`)
- Denise (`qcat_6b8e0581-0248-491b-9c1e-9171e4ad2290`)
- Descent (`qcat_5b5351ac-96a6-4440-a055-78847df32c8d`)
- Descent (`qcat_bf22cc2e-6161-44a1-8aa1-214d402c8f91`)
- Descent 2 (`qcat_ac3811b0-2eb2-4300-935b-e71d0d1122f4`)
- Deus Ex (`qcat_d840dca5-6299-4365-8f72-e9b89d90974f`)
- Dink Smallwood (`qcat_f1236d1d-614f-4d18-a45c-d0b24c5cace3`)
- Dinosaur Planet (`qcat_36eaf3f6-af79-44df-ad19-c1a95edd8610`)
- Discord Times (`qcat_faf4a37f-4814-4e1a-b7bd-d911cd818a14`)
- Disney's Hercules (`qcat_e57ea708-8d41-40e3-a087-0aca4ca84774`)
- DoDonPachi SaiDaiOuJou (`qcat_2a39fe57-02f6-4e58-a6a7-93d24fb6022f`)
- Donkey Kong Country Returns HD (`qcat_1faa07df-00f8-4e9c-8562-4e8033443dbb`)
- Doom (`qcat_1535a1e2-c982-4ef6-8be4-bafc14683746`)
- Doom (`qcat_3f5b040b-24e6-4244-8a7a-540b4561e90e`)
- Doom (`qcat_c96e04e3-1e04-43ab-b177-7c845d6618c4`)
- Doom (`qcat_21779503-6364-4f90-9dfe-df5cd52245a5`)
- Doom (`qcat_9b2b12df-3deb-473b-8e19-9a02ef6cf15d`)
- Doom 3 (`qcat_8e9c98ea-35c3-45d9-8ca9-d80c20eda31b`)
- Doom RPG (`qcat_ccea943b-9d6f-4b64-9b4f-9ae2ad183efc`)
- Dr. Mario (`qcat_c082b5f5-867c-4083-b82b-ff886555120c`)
- Dragon Ball Z: Budokai Tenkaichi 2 (`qcat_33178959-395f-4bfb-9744-fda23fde2d45`)
- Duck Game (`qcat_6d3899f4-09e3-4550-9013-5f048d251115`)
- Duke Nukem 3D (`qcat_5c71fc07-9755-4654-9d74-be373110090f`)
- Duke Nukem II (`qcat_941f2f6c-9346-497a-8097-b2404aa84245`)
- Dune II (`qcat_43e68227-2d6d-4f4c-9402-0ffca39ae157`)
- Dune II: The Building of a Dynasty (`qcat_dceaabea-17e8-4dc0-9a34-5f74076acc44`)
- Dungeon Crawl Stone Soup (`qcat_6a47cb71-7b50-4dc0-aaa1-4ef7289e0820`)
- Dust Racing 2D (`qcat_f1835cbc-f68c-4cb6-abf7-3bf506de0837`)
- Ellas War (`qcat_d98b4911-60c7-49a1-94cd-08d090b7a311`)
- Emergency Call Ambulance (`qcat_3b4c0a46-1720-4ade-865d-c4fab9de27d3`)
- Endless Sky (`qcat_a701eb7f-54ab-4d2e-99c8-c575384d7a45`)
- FaFa Runner (`qcat_cd58a5cd-9d56-4cf7-bea0-3406400982a4`)
- Fallout 1 (`qcat_edcd1040-9353-47a2-a6ef-65e949c7aa23`)
- Fallout 2 (`qcat_2bc0fe25-98f1-4438-9ae6-bc4cb27b8e54`)
- Feudal Tactics - Medieval Strategy Game (`qcat_ed5e5f73-a54b-4fcc-a14b-70cd04c8e730`)
- Final Fantasy IX (`qcat_b93e44d0-0711-48a8-b567-67666f308773`)
- Fire Emblem Engage (`qcat_6b199159-3fd0-4cbc-9e74-2ba56821e59a`)
- Flare: Empyrean Campaign (`qcat_b04aaefc-b495-4177-b2ff-093e87405c13`)
- Flycast (`qcat_38c1785d-5723-46ef-bb1d-a395db83f0c6`)
- Freeciv21 (`qcat_50a9807d-602a-459b-9134-1a708b75c40d`)
- Freegemas (`qcat_40fb6708-0a93-4395-90a7-b96757313b6b`)
- Freelancer (`qcat_36deffa2-ecf9-4ab6-b976-c19e14837a31`)
- Freespace 2 (`qcat_06275a40-13d9-40fd-b8c8-f3cd2ed31a00`)
- Freespace 2 (`qcat_0d554509-11a6-4db3-a3ac-e4cb72f0a241`)
- Friday Night Funkin (`qcat_299d4931-d1c4-455b-ac46-09a44cfb6fe9`)
- Friday Night Funkin' (`qcat_84a5f646-ad41-452a-befe-09e93e2d0492`)
- Friday Night Funkin': Benjine (`qcat_6e5c4ca5-694e-4703-bc9f-32c59facb485`)
- Frontier: Elite II (`qcat_5747daa7-81c7-43a6-b71d-b4cb5f993296`)
- Frozen-Bubble (`qcat_936b43cd-a635-44c1-85ae-b2d3bc259899`)
- FusionFall (`qcat_0eff6305-fc78-4a16-b443-5f85d34aab0e`)
- G-Police (`qcat_d0e5552e-863c-4ff2-b009-4efaf00a2628`)
- G3M (`qcat_c648199b-1157-4a76-bf81-7013c3fe1053`)
- Gabriel Knight 3: Blood of the Sacred, Blood of the Damned (`qcat_00757667-0dc1-4c93-9ad6-2b19190caf30`)
- Gangstar: Miami Vindication (`qcat_454486bc-6fc1-4ca2-9001-fe20345f8567`)
- GearHead Caramel (`qcat_6f831379-f35e-4b06-91d2-26cc56ff5dfa`)
- Generals Alpha (`qcat_107bb0d4-ab00-415f-9048-d49975e94f45`)
- Glest (`qcat_03594e7c-a409-45de-a912-746b708a76b0`)
- GnollHack (`qcat_96e00c68-2a0d-44de-8b88-d5f9e52b1ae7`)
- Go Go Ackman (`qcat_7766a916-4e15-4b41-b3ac-19bc633b5226`)
- God of War III Remastered (`qcat_f3d60984-cade-4978-bd7a-f49b725bea47`)
- Godot Engine (`qcat_0e622b46-ad74-48a9-995d-6b4a8bf3046e`)
- Gothic (`qcat_328fdb33-a6c2-4db1-9f12-1ff2146b37a5`)
- Grand Theft Auto: San Andreas (`qcat_cf295ac7-9998-493e-a5b3-5702bc72e874`)
- Gravity Rush 2 (`qcat_f1faaf5f-8340-435d-837a-d4e83533f227`)
- Gravity Rush 2 (`qcat_16e37481-1a36-4c75-abc1-d1a959ba0e8f`)
- Greedy (`qcat_33a3deea-74c0-4930-9349-0e0d972c9bd0`)
- Green Lantern: Rise of the Manhunters (`qcat_b76ac4c5-99ec-48c4-bcb2-59c44e2da037`)
- guac (`qcat_8f9908b4-cdf6-4ad3-9282-bb262b5f06d9`)
- Guitar Hero (`qcat_2ffa1ee3-f000-4748-8a72-de4a6e425dda`)
- Halo 3 (`qcat_666dd1ef-560c-4ce6-952a-8ccc3697d677`)
- Hard Vacuum (`qcat_5f45d3b0-300a-4bab-9192-15a6617523cb`)
- Harry Potter and the Philosopher's Stone (`qcat_719f3223-4928-48e1-88f7-51cd7b5f186b`)
- Heart of Darkness (`qcat_df969787-8e03-4930-b4fd-5e2db8c866ef`)
- Heretic II (`qcat_e5614cdd-3cc6-4e99-90e0-f641d6e83d39`)
- Heroes Lore: Wind of Soltia (`qcat_7c8cb352-17f8-4f6e-a216-db354ed66b33`)
- Heroes Lore: Zero (`qcat_d73a7fbd-907d-47a9-913b-b2db5a8c76e7`)
- Heroes of Might and Magic II (`qcat_77505aa8-7da8-4c04-84f3-4c73ff7783b1`)
- Higurashi When They Cry Hou - Ch.1 Onikakushi (`qcat_567265f3-26d8-4e61-9254-d16abf94f322`)
- HITMAN World of Assassination Trilogy (`qcat_8891176b-ac22-43d1-9354-7e429a48aae8`)
- Homestuck (`qcat_ad355087-b099-4314-801f-72e3c59356eb`)
- Hovertank 3-D (`qcat_dbabf1e6-d384-4fbc-90e9-aeb77bb85e15`)
- Import Tuner Challenge (`qcat_fd90dadb-a4ba-4016-ab17-ac74da572fb5`)
- IMSA World Championship Racing (`qcat_595a0714-22c7-4878-8da2-5c49564708e7`)
- In the Groove (`qcat_dfc0ec65-322e-49bf-a776-e7e120249461`)
- inFAMOUS Second Son (`qcat_107190c3-6237-428a-ab2c-b4ee82865061`)
- Interlude (`qcat_b1962f59-3900-428c-b807-522df42688b7`)
- International Doom (`qcat_0fe04f7d-2928-4ec1-bb14-8ca3ec31d7c0`)
- Interstate '76 (`qcat_deaac74d-01d1-4cdd-861c-4099029a540b`)
- Iron Seed (`qcat_c3a7a2f2-2bd1-4f92-8c5a-4faab737127e`)
- Jagged Alliance 2 (`qcat_28f8c087-add6-4e9f-867c-ac8300d4a39f`)
- Jak and Daxter: The Precursor Legacy (`qcat_3b346cb1-4ca9-4ee9-8cbc-796e1bcb77a0`)
- Jazz Jackrabbit (`qcat_751a9054-5aa4-49cd-a4a3-354f55c84e6c`)
- Jet Set Willy (`qcat_b63da184-3ea7-4fd4-9532-48883deac9bf`)
- jgenesis (`qcat_343551c3-e1d8-4833-a1a5-3e1a2d343314`)
- Katawa Shoujo (`qcat_d0af5797-1e57-4dd2-ba8a-ae71e459824d`)
- Keen Dreams (`qcat_c742ef50-5ce7-4984-962d-b88f740e5fed`)
- Ketsui: Kizuna Jigoku Tachi (`qcat_9038277c-53c8-4077-8c43-f6e359afb55d`)
- King's Field (`qcat_a3f25e66-5a54-4a89-9e9e-781ecbe6be8b`)
- King's Field (`qcat_d80eef4d-0f24-4837-a539-96b59703c63b`)
- King's Field II (`qcat_bd882158-0a3a-4cb3-9777-51dbf85e7025`)
- King's Field: The Ancient City (`qcat_93b9a627-07ec-47e1-a8ea-c01a153a3ebc`)
- Knockout City (`qcat_ce7fc900-9bb2-40ff-a2b7-14b2466a198c`)
- Knytt Stories (`qcat_698540b2-5fc9-4ac6-af4f-c2de1e8bc3ec`)
- Krush, Kill 'n' Destroy Xtreme (`qcat_a9b0fb1f-65f2-4b0c-920b-034a64824be5`)
- Kult: The Temple of Flying Saucers (`qcat_66a3695d-4992-4492-affd-17edc4d92711`)
- KytyPS5 (`qcat_912b2f89-21e9-4387-bfa5-d5098ec1e4b4`)
- Larn (`qcat_7caf3612-b4fd-4407-a59a-60b923ecca60`)
- Larn (`qcat_5abcc6a0-9d0e-42bf-9e4b-b4cd6109c804`)
- Larn (`qcat_774ac987-857f-444e-bb08-578863992878`)
- LEGO Island (`qcat_878db0f7-5376-4219-a47a-da56e5cab86b`)
- LEGO Universe (`qcat_caf65fcd-f2bb-43d4-a6b8-3815aaf759bd`)
- Libre TrainSim (`qcat_9f43dedf-f894-45b4-9dc0-54b37c2ad3b4`)
- Liero (`qcat_10bf3c75-b3b9-41c8-8373-69fdbf6dab37`)
- Lightspark (`qcat_2863dd80-bbe8-4a7a-8c84-c965f4455a9c`)
- LinCity-NG: A city simulation game (`qcat_4ede563f-43f7-46d5-b781-e376b2e3accf`)
- Little Fighter 2 (`qcat_9d3bace5-2e24-4bea-8007-9050de85665d`)
- ludo (`qcat_c6fc1d33-810e-46e5-8e4b-6a3b5f3e0416`)
- Lugaru HD (`qcat_c215097a-207e-4ef7-b4aa-c965e0894233`)
- M.U.G.E.N (`qcat_5a6719f5-24d7-4456-b7f6-e6c346eb968f`)
- Magic Carpet 2 (`qcat_5fa467bd-ba3c-48ca-bc11-37fb0d8ea8ed`)
- Magic Carpet 2 (`qcat_af13afff-1b44-49bd-8253-725af77ef2fa`)
- Majesty: The Fantasy Kingdom Sim (`qcat_ad00b17f-a618-4095-bcde-550e124e746f`)
- Manic Miner (`qcat_f9e6a308-325b-4614-9b1e-4f36cf37a53d`)
- MapleStory Thief Edition (`qcat_31520dc9-5b8c-4b3d-aff3-60ffcfa90894`)
- Marathon (`qcat_8dc5b613-1edc-4728-903a-27905cd0ec58`)
- Marble Blast Gold (`qcat_3c4d41d7-c5b9-4894-a44e-4e5082a4eb6d`)
- Marble Marcher (`qcat_9d58508c-e326-4976-af6b-78a4961d59b4`)
- Mario Kart Wii (`qcat_c2630296-0fcc-46a9-9b20-9f4981f4f951`)
- Mario Kart World (`qcat_bde8ddc5-23ef-4c57-a737-7d1c84f84e4d`)
- Mario Party 4 (`qcat_50946d71-4923-4887-8a26-5c2f7061ebad`)
- Master of Magic (`qcat_7a9edd7a-0a41-423e-b6c0-098b916a880b`)
- mechanicat-oramods (`qcat_794ce899-029c-4d37-b3fc-a9ff20c29939`)
- Medal of Honor: Allied Assault (`qcat_5b43ab69-2264-43dc-95a9-d140030c4b9f`)
- Medieval Warfare (`qcat_5dee2853-00e6-4496-9df1-1d279e7b617a`)
- MediEvil (`qcat_a9fc516c-66a5-4a8d-8752-5bfb0db5d3d3`)
- MediEvil (`qcat_06ab3d89-48d0-4a5e-b0ff-bbbaf44f5b26`)
- Mega Man Battle Network Legacy Collection Vol. 1 (`qcat_9f770a99-fa39-4099-91e7-33d4b1c3bc02`)
- Mega Man X Online Deathmatch (`qcat_90167105-995d-4697-9bff-162651fc6e37`)
- Mega Man X8 16-bits (`qcat_b3b49ca6-61e2-493a-9fab-c7a738c316de`)
- MegaGlest (`qcat_329a3001-ccad-4290-8168-06d8ed060d78`)
- MegaZeux (`qcat_99ca3de5-e108-466c-b4c0-08c02c5a0889`)
- melonDS (`qcat_bfb3e4ac-edaf-4d75-8870-6a0cf1444292`)
- Mesen (`qcat_5678f008-de82-4254-925c-7b2fbd9d2a24`)
- Metal Gear Solid Mobile (`qcat_bc1594ae-4186-44f0-a1e0-4b46612c12f8`)
- Metal Gear Solid: Portable Ops (`qcat_108ee2b3-85ae-4147-a7d2-367b3105556e`)
- Metroid II: Return of Samus (`qcat_55a704fb-2556-44f1-8d2c-0546e10a04bb`)
- Metroid Prime Hunters (`qcat_687c2c06-6c20-4626-bbc3-4f3eaf607f6b`)
- Metroid Prime Hunters (`qcat_b0255071-065f-4a5a-a3e4-c5642e4fce6e`)
- Microsoft Minesweeper (`qcat_2b908e36-0082-4ea3-8f8b-ae2af1950a9f`)
- Mighty Mike (`qcat_abda5180-a703-4181-8b91-5cc506d165bb`)
- Minecraft (`qcat_4e2ff9d7-c890-4c36-8c49-031bcf820e6d`)
- Monster Hunter Tri (`qcat_04e767da-a393-43ac-99c1-9eb4c3ee8008`)
- Moon Child (`qcat_730b7c7b-6930-4647-b304-05e5b9dc9b30`)
- Mortal Kombat Komplete Edition (`qcat_c5b9ceeb-7c89-4464-a841-624ae5adc256`)
- Mortal Kombat: Shaolin Monks (`qcat_3fad9370-2c08-4637-a667-34804f4a6677`)
- Mupen64Plus (`qcat_999c8a68-c952-49e4-9813-1edf035447b3`)
- Muse Dash (`qcat_31271ca4-afa6-476b-b285-82880f954385`)
- Museum of All Things (`qcat_3092c803-4e33-48d5-8932-38fcada23d24`)
- MustaphaTR-s-D2K-Mod (`qcat_962986a8-9722-4be6-aac8-197928528bf2`)
- N2O: Nitrous Oxide (`qcat_6b887583-767a-4e0b-924b-14db9af4a6fe`)
- Naev (`qcat_2d9457fe-2e1b-4a67-b1ac-ae824fc9743c`)
- Naikari (`qcat_377049ab-1db4-4a97-afb3-374482b437f2`)
- Nanosaur (`qcat_c290c383-4a4c-43da-9aa5-8c6fa41cbcd0`)
- Nanosaur II: Hatchling (`qcat_375ab0a5-cb4f-4fdc-915f-f9628e31e949`)
- NASCAR Thunder 2004 (`qcat_db626063-8d67-4b0c-83c5-0c51a89b1d40`)
- Need for Speed II: Special Edition (`qcat_cadf655a-90a7-49f4-b7b0-9a2ac533ee5e`)
- Nestopia (`qcat_088fb1dc-ea58-454b-942d-714135076d92`)
- New Super Mario Bros. (`qcat_ee24e0df-5e30-4ddd-8e0c-1ed2b16cdf99`)
- New Super Mario Bros. U (`qcat_00271e5d-6590-486a-ba07-c2ff74a7ceed`)
- NHL 19 (`qcat_1dbccef1-3001-494e-beeb-fc01a3a1d898`)
- NHL 21 (`qcat_414a5419-b614-4ee2-8089-d1c19a5df516`)
- Nocturne (`qcat_98e1c523-f3f4-4302-9822-522b86d9dd9f`)
- Nyrna (`qcat_fb8d20a7-0523-442d-9817-5da1e9ee2189`)
- Obentou (`qcat_1773908f-ac9d-4efa-92dc-d750c824097b`)
- One Must Fall 2097 (`qcat_d5c320cf-2994-4b25-b303-f4d4f61ac1ce`)
- Oolite (`qcat_945512d7-67bd-46f1-a380-fd26c27b3652`)
- OpenBOR (`qcat_97443f54-b097-4f5c-9069-149449365510`)
- OpenRA Soviet Mod (`qcat_f181b241-a62e-4399-93e6-2ae814d00212`)
- OpenTaiko (`qcat_56cc6e87-b027-45c0-b107-7abdda3e4ebe`)
- OpenTTD (`qcat_eb626782-47eb-4436-94fd-65dd7db0e1d8`)
- Orchid (`qcat_d0963f9b-6acf-4ce5-bab3-7dc7875ac53d`)
- osu (`qcat_4e61de14-9816-412d-a9bf-0bf0a2dc7912`)
- Otto Matic (`qcat_9803a18c-87e5-4a66-9e8a-6d0f6f1ea31f`)
- Outpost 2 (`qcat_51e935fe-1c43-455c-ae38-2164d1e36cdd`)
- P.T. (`qcat_a042ce61-909b-4fdc-b15e-b47e0c95850a`)
- Pac'N-Jump (`qcat_c8c69cfb-134f-4191-9847-ea60c2218e60`)
- Panzer Dragoon Orta (`qcat_fe76d0e0-039d-4957-b587-5a78b7889346`)
- PCem (`qcat_787e1273-064d-4080-b770-6c3b1ef9630c`)
- PCSX2 (`qcat_e7c72c0c-b9c4-4323-8e68-ee117f0efa73`)
- PCSX2x6 (`qcat_4b2a6ca3-2bd5-4c69-be60-ed63f1aa044c`)
- Phigros (`qcat_e8e6824d-4c59-4bba-b756-eb383c4871db`)
- Pink Dawn (`qcat_e776e80b-6f05-4c13-b714-2a76e3733cdc`)
- Pioneer Space Simulator (`qcat_f89ac2fa-c7d7-4d46-8aae-08155cf3e49b`)
- PlayStation 2 (`qcat_d64730f2-d0ea-4630-9b03-1a90a18c53a4`)
- PokeRogueOffline (`qcat_9d0a1c5a-17e7-458c-939a-11c3ba310237`)
- PokeWilds (`qcat_37797355-3f0c-4d33-aa1d-2040e7b0e703`)
- PPSSPP (`qcat_eabed3be-a26e-41df-8068-90deeaa14dc6`)
- Principia (`qcat_e3ec4f73-c548-4e8a-a46b-e1f6ac3d872d`)
- PS5 (`qcat_8468ba65-8c31-45d4-9427-9e044b7e7bd1`)
- PsychEngine (`qcat_88c02fe6-8f03-4ded-9fa9-ef530f59dfc3`)
- Puzzle Moppet (`qcat_3f2705cd-7484-47bf-9123-ca01c2348dcd`)
- Quake (`qcat_dcb7bed0-b146-4a5b-a760-a49330e5c4a9`)
- Quake (`qcat_617f5e49-04da-4250-8838-3eedf52fc89f`)
- Quake (`qcat_f70fc814-08a6-4491-8591-0d37a328b62e`)
- Quake (`qcat_783691bb-6dca-4f61-8f31-d79ab96180f1`)
- Quake (`qcat_3d8b8126-7957-4556-b997-377a22013776`)
- Quake 4 (`qcat_246f25c9-27bd-44f8-9956-b27cb39692f9`)
- Quake II (`qcat_ad687df6-1454-416b-8479-f55ede09e7a9`)
- Quake III Arena (`qcat_79fd6261-da51-4346-a76c-3d2c3e9a40bf`)
- Quetoo (`qcat_9addc3cd-e8f6-4545-98bf-c9355bb2a17f`)
- r2modman (`qcat_9007506f-13eb-41ea-967d-aad340f0fcd3`)
- ra+ (`qcat_83047da3-80ba-40ac-881f-a190f67f72a0`)
- raclassic (`qcat_8ec1f6b4-ae31-4cfc-970d-a0634e66fbf5`)
- Rage of Mages (`qcat_d9d651b3-0710-48f1-88fb-7dd8b940bbe3`)
- Railroad Tycoon (`qcat_72c33473-bb81-4015-96ac-a30cc4dc6f26`)
- Reckless Drivin' (`qcat_40e5a2b9-662e-4ac1-9c6a-c5085388cf03`)
- Red Alert: Unplugged (`qcat_6f1e2e13-e016-4629-831d-b4bdd97315ad`)
- Red Eclipse (`qcat_bdcd5459-1460-48be-8c1a-bd555764a0ca`)
- ReTux (`qcat_9962fa90-153c-495d-85db-ba332c54b7b7`)
- Rhythia (`qcat_44a67fa3-0757-46bc-8466-2335ce5ca44c`)
- Rise of the Triad (`qcat_ae3e49cb-6e33-425a-a840-39cbaaf22bb9`)
- rockbot (`qcat_80b21c1c-6534-4e91-a34a-4d6c64dbfce0`)
- RollerCoaster Tycoon (`qcat_181c2b2d-0471-4eb2-ba40-66ec16f9df2f`)
- RollerCoaster Tycoon (`qcat_927a18b9-9b8a-44d0-badd-232a466928d3`)
- RollerCoaster Tycoon 2 (`qcat_982474da-37b4-432c-b9e6-eff8b4c54c7b`)
- romm-cli (`qcat_ecb26d50-c2e2-4317-80a5-f8556a11874c`)
- ROTA: Bend Gravity (`qcat_f1e532d9-e34e-4fc2-b942-0f247bb31a15`)
- Rule of Rose (`qcat_b0524281-450c-4aa4-9559-0fb06461d07d`)
- Runescape (`qcat_d3d587a4-c213-44f1-ac6a-9179abaa6e03`)
- Rusty (`qcat_93315b42-f609-462d-a7f6-a6cfebf2ede9`)
- rusty-psn (`qcat_8803f807-5615-4a63-a06b-d842dfd88170`)
- Saboteur II: Avenging Angel (`qcat_d183f6c6-0eb6-41d9-a83f-31fda3c64880`)
- Secret Maryo Chronicles (`qcat_8d154587-5900-432b-80f7-bc735aed220d`)
- Sega Saturn (`qcat_c92d911c-3dc7-498b-a2ca-bcea5507afa3`)
- Septerra Core: Legacy of the Creator (`qcat_962fc963-fd79-4750-b63d-28c961d7b51f`)
- Serious Sam Classic The First Encounter (`qcat_e43af53b-b619-4507-b2df-79c84c028bbc`)
- ShadPS4 QT Launcher (`qcat_7e16c987-292b-4703-80cb-fd409c5ce173`)
- Shattered Paradise (`qcat_1d2c7901-da69-4e46-a85b-7863ba79c9f7`)
- Shattered Pixel Dungeon (`qcat_7ce5bce1-e4e6-4eb0-a836-a445cc15f506`)
- Shin Ryu Mod Manager (`qcat_aa84e07d-a781-4b87-995f-a4854f3833ac`)
- Sid Meier's Covert Action (`qcat_3a17966d-f3b3-4a14-8444-8614bb6a3405`)
- Sid Meier's SimGolf (`qcat_b50e195d-762e-462c-b906-dccdc6920485`)
- Signus: The Artefact Wars (`qcat_cf8f1dab-5d68-4e59-9499-2e031d77814d`)
- Silent Hunter (`qcat_11c0d54a-adc3-4ae9-b763-b3fd752e8e6e`)
- SimFarm (`qcat_bfcddea1-acc5-4a82-99a9-a45f9062008f`)
- Simutrans (`qcat_e15c38ef-0836-4c09-9fe4-bc9ab070696b`)
- SkiFree (`qcat_b10e7447-5532-493d-97e2-ff621a89ece1`)
- Snowboard Kids (`qcat_961d6d07-f678-43c8-83ad-c110ff0bbdad`)
- Sokoban (`qcat_73cfb655-26f6-44c6-965e-40a77d4e9a3f`)
- Soldat (`qcat_064e4622-0e19-46a3-86d4-4871194f2531`)
- Sonic Adventure (`qcat_e6dd06fd-f0c7-4c23-99f8-41d70f56ba57`)
- Sonic Adventure (`qcat_e9c8e452-14cb-4c66-b614-6df37cc49c37`)
- Sonic Mania (`qcat_6831e42b-5125-4c11-acdf-39a250dc8776`)
- Sonic Mania Plus (`qcat_9c7acb97-55bd-4a69-a226-6253ec3f0ce8`)
- Sonic the Hedgehog (`qcat_111da431-05ae-42e1-af27-25162d91575e`)
- Space Station 14 (`qcat_d6bc52f8-8c26-4973-ade8-5174bee94522`)
- Spelunky Classic (`qcat_53ce8913-29f4-4ec3-8d05-07fc80d7afac`)
- SRB2Kart (`qcat_76c8b337-9d19-453c-b253-80fd2653861e`)
- Star Ruler 2 (`qcat_81f84ba5-0a55-4ee0-87d8-c1dda0c9ed61`)
- Star Trek: Voyager - Elite Force (`qcat_26accbd9-3374-43a9-8f5a-5c2401b17163`)
- Star Trek: Voyager - Elite Force (`qcat_c739e6b1-e0f5-4b1c-b4e4-d862cad350bf`)
- Star Wars Jedi Knight II: Jedi Outcast (`qcat_2aabd62e-7f12-4209-be28-e036e8a3d69b`)
- Star Wars Jedi Knight II: Jedi Outcast (`qcat_c0d807fa-4073-4d87-a1ff-136cce39af50`)
- Star Wars Jedi Knight: Jedi Academy (`qcat_d8e7bfce-e26a-4f11-8a7b-73a2f2e78324`)
- Star Wars Jedi Knight: Jedi Academy (`qcat_58a0c995-d123-4a8c-a00d-42831196a3d8`)
- Star Wars Jedi Knight: Jedi Academy (`qcat_8505f88e-4764-4969-8d85-a06c5366db0a`)
- Star Wars: TIE Fighter (`qcat_12e07c2b-8d91-4a1d-835a-444e2a1e3dcf`)
- Star Wars: X-Wing (`qcat_c9998b84-20a9-497e-8b66-bf35852010b6`)
- Star Wars: X-Wing Alliance (`qcat_e23ca3e6-7c46-4d9d-b908-451be4346807`)
- Star Wars: X-Wing vs. TIE Fighter (`qcat_c4f71bfa-1a09-4552-8b07-7eceb1e290e7`)
- Starbound (`qcat_47801908-0a4f-4a4f-a1bc-4820708a86f1`)
- StarLancer (`qcat_debeec5e-acd7-4038-b88d-29ff974ef626`)
- StepMania (`qcat_be96eefc-a0d5-450f-82f6-b2f3c06bdb4a`)
- Street Rod (`qcat_1a0701b5-b178-43bb-b423-62fd0da3b5d9`)
- Strife: Veteran Edition (`qcat_08ec9be7-ede7-4a1c-9a16-7d378371af04`)
- Stunt Car Racer (`qcat_cbfc62c6-8c58-445d-a33f-fe98909b3bb8`)
- Supaplex (`qcat_057ca0e7-dd4f-4c81-8eb2-857e324fa2b4`)
- Super Hexagon (`qcat_2c7819ac-701e-4dd7-a20e-05c6ce1fe9b0`)
- Super Mario 127 (`qcat_6c4c0bb5-6f08-476b-9a5a-e3b65601146f`)
- Super Mario Galaxy (`qcat_8b0b6661-d682-4348-8b99-27a0beb16052`)
- Super Mario War (`qcat_1a40fdb8-d704-4c59-ae05-0dd9dd68c902`)
- Super Mario World (`qcat_05327acd-f534-43c7-86c2-f0a563cb0600`)
- Super Nonogram (`qcat_91e879f6-c648-4287-a90a-8a0ae74b881b`)
- Super Smash Bros. Crusade (`qcat_9cbdaf17-c9d1-4605-9d30-9a91cce84dcf`)
- Super Smash Bros. Melee (`qcat_3433b0bb-545f-423e-b4d2-cf920cc32228`)
- Super Smash Bros. Melee (`qcat_06880ca7-433e-478c-bd26-f36e24affa54`)
- Supermodel (`qcat_699de142-8099-4d56-bf17-cc75caa6449c`)
- SuperSnes9x (`qcat_01e406d7-0922-427f-bd0b-30b78993dda6`)
- SuperTux (`qcat_8697b608-46ef-4be6-a760-5c951c187fee`)
- SuperTuxKart (`qcat_4b081f59-e40c-4ef2-826f-fbb36c47ea80`)
- Swarm Assault (`qcat_b6baf006-b42f-4929-b9c3-d54837e5b396`)
- Syobon Action (`qcat_76af7623-1dc5-4338-8c58-8c61214add15`)
- System Shock (`qcat_e55c1de4-2df7-4c34-a890-1f59dcb80e46`)
- System Shock (`qcat_d7191e68-319b-4ac9-9af1-3a0fed377b73`)
- Tabletop Club (`qcat_36255f49-d195-4a81-8208-4fa61179c6ee`)
- Tails Adventure (`qcat_b5d002c9-7b45-46c5-b7a6-ba2a924d0327`)
- Team Fortress Classic (`qcat_da452c8f-2563-4b41-8f0c-40b583088d4e`)
- Teeworlds (`qcat_2f18964d-4f72-47d2-8970-d9f65565c24c`)
- Tekken 3 (`qcat_4406addc-ba6a-43fd-9ec3-62789d31485b`)
- Tetris (`qcat_04aa9a67-227e-41ce-a418-24ee36c3ea75`)
- Tetris (`qcat_ee45d3bb-533c-4a0e-9409-81f9faf41097`)
- That Trademark, the Roguelike (`qcat_ba28fd72-f1e0-483d-8f2c-34583db3efa9`)
- The Catacomb (`qcat_ff4ab017-a528-4728-b558-24e983a3f65c`)
- The Duskbloods (`qcat_0b5b5fd8-497f-4ef1-b92e-36a5ccc33f4a`)
- The Elder Scrolls III: Morrowind (`qcat_b90415d0-8244-4b92-973a-0fdc757101af`)
- The Great Battles of History (`qcat_6a1b23be-e504-49eb-a456-f14c81b0366b`)
- The Last Guardian (`qcat_554012c4-3ad9-4513-8f07-21aa706dcbc3`)
- The Legend of Zelda (`qcat_5ee12d9e-58ea-4dd6-91ef-abae8d709a24`)
- The Legend of Zelda (`qcat_86be1e70-c61a-47d6-9075-167f0acc8d96`)
- The Legend of Zelda: Link's Awakening (`qcat_595b165e-3ac2-48e5-bdda-4449d691d87b`)
- The Legend of Zelda: Majora's Mask 3D (`qcat_db4116c9-bb8a-4cd3-903d-853e0b083f3d`)
- The Legend of Zelda: Ocarina of Time (`qcat_f245fa8a-291d-4bab-9e2f-6148a6651f49`)
- The Legend of Zelda: Ocarina of Time (`qcat_4664aba4-9858-46ea-a2d4-ed3fe3b4a643`)
- The Legend of Zelda: Ocarina of Time (`qcat_c0313395-d2c1-49b3-b9ea-87e231db72f3`)
- The Legend of Zelda: Ocarina of Time (`qcat_6e90b61a-87e6-4e82-a25b-febcef99d924`)
- The Legend of Zelda: Ocarina of Time (`qcat_a1ada357-e507-41bf-ab18-779c4a998795`)
- The Need for Speed Special Edition (`qcat_a718e8ef-346f-4c6f-81ab-1a5dd15cfdcc`)
- The Powder Toy (`qcat_a445c029-072b-425b-b58c-647d2b927f68`)
- The Settlers (`qcat_2202811f-30de-4486-9ee3-7cc414cc9096`)
- The Settlers (`qcat_e904c992-d0a2-42d6-b107-f6e2228182a4`)
- The Settlers 3 (`qcat_83a0d5a3-d68f-4a9c-b493-75a5f8814ef0`)
- The Sims 2 (`qcat_d7efa535-29f7-406b-a810-4ed211cc43c5`)
- The Ur-Quan Masters (`qcat_79e0892a-a820-499d-a43e-ec8bee3b2202`)
- The World Is Not Enough (N64) (`qcat_122953bf-4910-49ed-9814-d3fc32d27ce6`)
- ThinkTanks (`qcat_e1bff066-e81d-4d5a-8eee-a04eb9aa594e`)
- Threadbare (`qcat_66ab09bc-aa10-4dc0-b6b8-e8a23998b13c`)
- Thrive (`qcat_28097859-dfd5-4fb9-b86a-2edba83bf211`)
- Tiberium Dawn Apolyton (`qcat_109b7499-c8ca-441b-9f7f-bd482aea6ba9`)
- Tomb Raider 1 (`qcat_50383a23-47a0-4e6e-ab24-89bd34fb8f78`)
- Toontown: The Grindworks (`qcat_41f9887a-81ef-49cb-aad5-35b8c81a3e1a`)
- Top Spin (`qcat_a4d8c9c2-4caa-4b1f-8a71-b422625ba5fd`)
- Touhou Koumakyou: The Enbodiment of Scarlet Devil (`qcat_b91faf2a-2343-427c-84af-779b6f956b61`)
- Tribal Trouble (`qcat_777ef065-5bf5-410b-b5fc-32fe58e6b066`)
- Tux Racer (`qcat_9c1d704e-9976-438c-8f8a-bea4ba256039`)
- Tuxemon (`qcat_1253a8c3-7be1-4e21-b757-0bfbe6c0842c`)
- Tyrian (`qcat_9c4b5fa0-80a6-4fe7-affd-66ce2519e12e`)
- Tyrian 2000 (`qcat_80ab17d0-0567-4333-8a39-45ab6505ee6c`)
- Tyrian 2000 (`qcat_aa788c47-76b4-4921-b523-7d0ebe122350`)
- Ultima III: Exodus (`qcat_1d830a07-60db-4c26-b49a-17206d4d3702`)
- Ultima Online (`qcat_aaf342fa-2e70-44ba-b5d5-7b1808df6b5e`)
- Ultima V: Warriors of Destiny (`qcat_379119b5-dea3-4e05-90f7-a1075604caea`)
- Ultimate Mortal Kombat 3 (`qcat_f53f18f2-3b87-4520-afff-c6161f37a445`)
- UltraStar Deluxe (`qcat_b1bd3c88-4969-4742-88e3-fbbfab0d1d29`)
- Unciv (`qcat_5956efa3-5fff-43d4-857a-2575a37bc1e5`)
- Unhaunter (`qcat_a56e8038-ca08-43e9-babc-a8e004a5332f`)
- Unreal Engine 1 (`qcat_3acf3af1-c4b4-4b46-888a-54848ea52b3e`)
- Usurper Reborn (`qcat_8b4e8c49-3b81-40da-bdb7-7f1114c7844d`)
- valoren (`qcat_6a8d20bd-e46a-4561-af44-7c1a3fa059df`)
- Vega Strike (`qcat_fc0c0fa1-b18d-49fd-bbf3-f41cc470429d`)
- Warcraft II: Battle.net Edition (`qcat_51abc4ff-4dab-470e-bf29-2f5f74ce6108`)
- Warcraft III (`qcat_c543ac63-f559-446f-88e7-977c11e5141a`)
- Warzone 2100 (`qcat_544e84a3-1ed3-4bf3-8c49-a1c635acbec3`)
- Weekbox (`qcat_91beb8e0-bf4b-4c14-afff-eaa068aefb59`)
- Widelands (`qcat_778565e7-82ec-4d3f-8ee2-ed8ad9f06d53`)
- Wizball (`qcat_48839f57-156a-4bef-83af-0318edb7e6b2`)
- Wolfenstein 3D (`qcat_a7ab694c-3801-425f-93f0-9edf6cc05a21`)
- Wolfenstein 3D (`qcat_2b9dd234-a208-4311-8beb-7768d2119ae0`)
- WRATH: Aeon of Ruin (`qcat_77269506-2389-49af-ab64-14a2e1554148`)
- X-Moto (`qcat_ae89e1af-3c7f-43a1-b13e-fc81e662216c`)
- xemu (`qcat_4d0c6151-7e31-4d63-ad10-a3299b4cc00c`)
- Xenogears (`qcat_3c483265-05ba-4b0c-84a8-32177d951d6d`)
- You Must Construct Additional (`qcat_af88c048-89fa-4f4d-b2b1-bfa5b5ca80f9`)
- Z (`qcat_d5e9704f-7d0c-4e7b-a461-2ba8834e67dd`)
- Z (`qcat_7b9ac9eb-ebd6-4dea-b3cc-7aecdadcb435`)

## README unavailable (15)

The project repository had no readable README at `HEAD`, so nothing was inferred.

- Commander Keen (`qcat_cec77283-4ac6-4879-9d6c-75158cabd304`, `Dringgstein/Commander-Genius`)
- Diddy Kong Racing (`qcat_a308e3d5-8565-423c-8ec4-e75666d5bca2`, `cyscott/dkr-recomp`)
- Doom (`qcat_1ffc0d49-cdf7-4bbe-abab-bd8f7f4617d1`, `Helion-Engine/Helion`)
- DOSBox Pure Unleashed (`qcat_884dc208-6902-4521-af1c-944eac766d1d`, `schelling/dosbox-pure-unleashed`)
- Fish Fillets (`qcat_3603b6df-5dd8-4c2d-bca3-d1bc16036087`, `glitchapp/fish-fillets-remake`)
- l'Abbaye des Morts (`qcat_120ad04d-b6e1-4622-b84f-7372cf42b012`, `nevat/abbayedesmorts-gpl`)
- Legend of Sword and Fairy (`qcat_d95a3e29-dda1-417b-8725-60e2c5b2fd86`, `sdlpal/sdlpal`)
- Lode Runner (`qcat_c7561a56-c1a6-4f1f-84e6-ff25df824427`, `Ma-Pe-Ma/Lode-Runner-2020`)
- Pizza Connection (`qcat_6269e2a9-2f34-417f-9cf2-b5f40f5d2669`, `cowomaly/pizzalegacy`)
- Pokemon Legends: Arceus (`qcat_d8857ae1-914f-4244-8026-132c48be357a`, `mr.wifi1143/LZA-Recomp`)
- Prey (`qcat_9e5e14ce-5e38-44a6-964d-d43813a45946`, `FriskTheFallenHuman/Prey2006`)
- Punch-Out!! (`qcat_d00d99a0-197f-4807-b565-ca3ea528953c`, `fist-in/POW-Recompiled`)
- Ratchet & Clank  (2016) (`qcat_8160ef1c-f3b4-4555-a2d6-4b9341523c06`, `AndyALRLabs/ReCasted`)
- Ryujinx (`qcat_556af03f-1e18-41ea-8512-0d4028e81211`, `projects/Ryubing`)
- The Legend of Zelda: Ocarina of Time (`qcat_ee51ea33-6f90-44ff-948d-d0507161eb9f`, `MagicBeanDev/LongshotLauncher`)
