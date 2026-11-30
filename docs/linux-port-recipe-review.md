# Linux port recipe review backlog

Guided Linux entries whose release asset is accepted by the installer (after task 2.11) but
which are not yet marked `linux_reviewed`, so the D14 gate keeps Install disabled. The list
reflects the live catalog of 2026-11-29; regenerate it after catalog changes. The upstream README check
is in [`linux-port-recipe-upstream-check.md`](linux-port-recipe-upstream-check.md).

> **2026-11-29 policy change.** The per-recipe review gate was removed (task 2.14): this
> document is the record of the catalog review, not a gate. Every guided recipe with direct
> slots is installable; the marks below remain as history.

**Applied 2026-11-29.** The 76 ready entries were marked `linux_reviewed` in
`ports/overlay.toml` (the four with a known Linux launcher also name it). Gothic 3 and FINAL FANTASY
XIII, Sonic Adventure 2 and Gunman's Proof were resolved separately below — 80 in total.
Bloodborne's ARM64 entry and MX Unleashed remain pending. The tables below stay as the review
record.


## How each row was classified

- **Ready to mark reviewed**: every required slot is a direct file or folder pick (a ROM, a disc
  image, a loose asset folder) with no Windows extractor. Review still means opening the port
  once: the classification is about the recipe, not a runtime guarantee.

- **Check the Windows-shaped slot**: the recipe names an `.exe`/`.dll` as data. A static
  recompilation often reads the original executable as data and never runs it; confirm the
  port documents that before marking.

- **Needs an extractor**: a slot can only be produced by the Windows console-package extractor.
  Keep it blocked until a Linux tool exists.


## To mark a reviewed recipe

Add the catalog id to `ports/overlay.toml`:

```toml
[entry."qcat_…"]
linux_reviewed = true
```

Restate its `setup_file` slots only when the review changes them, because an overlay slot list
replaces the upstream one.


## Summary

- Ready: **77**
- Needs a look: **1**
- Needs an extractor: **0**
- Only an ARM Linux asset (also needs task 2.12): **1**


### Ready to mark reviewed (77)

| Entry | Catalog id | Required slots | Chosen Linux asset |
| --- | --- | --- | --- |
| Ace Combat 6: Fires of Liberation | `qcat_699f1b12-7ab7-4f1c-b906-f621665b243a` | ace-combat-6-iso (file; ext=iso; contains=-; dest=-) | ac6-linux-x86_64-20261004.tar.gz |
| Army Men: Sarge's Heroes | `qcat_5d68deb6-449b-46a4-accf-416fbdcc738a` | dreamcast-disc-image (file; ext=cdi,gdi,cue,bin,chd; contains=-; dest=-) | army-men-sarges-heroes-recomp-v0.1.7-linux-x86_64.tar.gz |
| Banjo-Tooie | `qcat_d576fb61-6fa1-4e08-9a86-2f3f1930d547` | banjo-tooie-usa-rom (file; ext=z64; contains=-; dest=-) | BanjoTooieRecompiled-linux-x64.tar.gz |
| BattleTanx | `qcat_0695d87e-37f4-4bd9-b74f-74d7c25fa7ca` | battletanx-rom (file; ext=z64,n64,v64; contains=-; dest=-) | BattleTanxRecompiled-0.1.5-linux-x86_64.tar.gz |
| BLiNX 2: Masters of Time & Space | `qcat_ccdc3cd0-41f5-494d-8f04-1988807389a5` | blinx-2-disc-image (file; ext=iso; contains=-; dest=-) | blinx2-wizard-v2026.11.2-linux-x64.tar.gz |
| Bloodborne | `qcat_8aa074e7-6176-4593-bcd6-040d69bf78e7` | eboot (file; ext=bin; contains=-; dest=eboot.bin) | bbhost-linux-v0.2.35.tar.gz, bbhost-steamdeck-v0.2.35.tar.gz |
| Bloodborne | `qcat_d679d61e-948a-4196-8c54-6fbd87875614` | game (folder; ext=-; contains=eboot.bin,sce_module; dest=game); libbbaot (file; ext=so; contains=-; dest=aot/libbbaot.so); libbbaot-2 (file; ext=json; contains=-; dest=aot/libbbaot.json) | bloodborne-linux-arm64-v0.4.tar.gz **(arm64)** |
| Body Harvest | `qcat_708ddd46-618e-4f32-9cac-3d0d076a1be2` | body-harvest-rom (file; ext=z64,n64,v64; contains=-; dest=-) | body-harvest-recomp-0.1.0-linux-x86_64.tar.gz |
| Call of Duty 2: Big Red One | `qcat_5aefc200-789c-4844-b14f-d8e740a1aa1f` | assets (folder; ext=-; contains=default.xbe,codmp_xboxf.xbe,media; dest=assets) | cod_bro-1.0.11-linux.tar.gz |
| Capcom vs. SNK 2 | `qcat_ca696b91-f5d9-41c2-ad49-b35eb559f995` | snkgd-sl (file; ext=bin; contains=-; dest=SNKGD_SL.BIN); 1st-read (file; ext=bin; contains=-; dest=1ST_READ.BIN); gdl-0007a (file; ext=chd; contains=-; dest=gdl-0007a.chd); cvs2 (file; ext=bin; contains=-; dest=build/cvs2.bin); cvs2test (file; ext=bin; contains=-; dest=build/cvs2test.bin); snkgd-sl-2 (file; ext=bin; contains=-; dest=build/SNKGD_SL.BIN); snkgd-sl-3 (file; ext=bin; contains=-; dest=build/gdrom/SNKGD_SL.BIN); snkgd-sl-4 (file; ext=bin; contains=-; dest=SNKGD_SL.BIN) | cvs2-linux-0.1.tar.gz |
| Conker's Bad Fur Day | `qcat_d3b11cbd-0a0c-4747-ae4e-7bd4d5620aad` | conker-s-bad-fur-day-rom (file; ext=z64; contains=-; dest=-) | ConkerRecompiled-V0.1.7-Linux.tar.gz |
| Conker's Bad Fur Day | `qcat_113c922a-e062-4511-b8ff-7881649930af` | conker-s-bad-fur-day-rom (file; ext=z64; contains=-; dest=-) | ConkerBFDReloaded-v1.4.7-Linux.tar.gz |
| Crash Bandicoot XS | `qcat_72c54b2e-fa57-4a92-8d43-f97737e554f8` | crash-bandicoot-xs-rom (file; ext=gba; contains=-; dest=-) | N-Larged-XS-v1.0.0-Linux-x64.tar.gz |
| Crystal Defenders | `qcat_83f05b42-5cf2-4638-b619-c09dac96d062` | crystal-defenders (folder; ext=-; contains=default.xex,Media; dest=CRYSTAL DEFENDERS) | Cristalis-linux-x86_64.tar.gz |
| DEEP | `qcat_a76df449-5000-465f-a935-7801da98dec8` | deep-jar (file; ext=jar; contains=-; dest=-) | abyssal-engine-1.30.0-linux-arm64.tar.gz, abyssal-engine-1.30.0-linux.tar.gz |
| Donald Duck: Goin' Quackers | `qcat_14c1ec16-e335-4889-8e7a-8d2451e5091f` | donald-duck-goin-quackers-rom (file; ext=z64; contains=-; dest=-) | GoinQuackersRecompiled-v0.1.16-linux-x64.tar.gz |
| Donkey Kong | `qcat_8184512b-2a0f-4473-a515-c3c15a31d7f3` | donkey-kong-rom (file; ext=gb; contains=-; dest=-) | DK94-Recomp-1.3.0-linux-x86_64.tar.gz |
| Dragon Quest IX: Sentinels of the Starry Skies | `qcat_1a21de3b-b6d8-495f-a258-62c48194dfa5` | dragon-quest-ix-sentinels-of-the (file; ext=nds; contains=-; dest=-) | DQ9Recompiled-v1.1.1-linux-amd64.tar.gz, DQ9Recompiled-v1.1.1-linux-arm64.tar.gz |
| Dragon Warrior IV | `qcat_e0960f64-dc1f-427d-86eb-40a3c71ff75e` | dragon-warrior-iv-rom (file; ext=nes; contains=-; dest=-) | DragonWarriorIV-linux-x86_64-1.0.159.tar.gz |
| Dyna Brothers | `qcat_6de4246f-707e-4c25-ba63-9f893239309a` | db1-en-v01 (file; ext=md; contains=-; dest=db1-en-v01.md); db2special-en-v02 (file; ext=md; contains=-; dest=db2special-en-v02.md) | DynaBrothers-v0.5.5-beta-linux-x64.tar.gz |
| Eternal Darkness: Sanity's Requiem | `qcat_7cf8aa92-74c9-4f40-983e-0e9625458573` | gedp01 (file; ext=iso,gcm; contains=-; dest=dump/GEDP01.iso) | EternalDarkness-linux-x86_64-202610242126-e9ff8d6.tar.gz |
| Excitebike 64 | `qcat_d81b8e02-c41b-4a4c-b628-3cc7aab8f96f` | excitebike64-us (file; ext=z64; contains=-; dest=roms/excitebike64.us.z64) | Excitebike64Recompiled-v0.1.24-linux-x64.tar.gz |
| F-Zero X | `qcat_215e3180-3aca-4896-a3ce-b8892b7835e1` | f-zero-x-rom (file; ext=z64; contains=-; dest=-) | FZeroXRecompiled-v0.1.16-linux-x64.tar.gz |
| Final Fantasy V | `qcat_d316903a-deb5-49ca-9dd6-870615a6e6d4` | ffv-jp (file; ext=sfc; contains=-; dest=ffv-jp.sfc) | FFV-linux-x86_64 |
| Golgo 13 | `qcat_e038cf96-ce69-457f-bd80-dc48bcaaa932` | golgo13 (file; ext=zip; contains=-; dest=golgo13.zip); g13knd (file; ext=zip; contains=-; dest=g13knd.zip); g13jnr (file; ext=zip; contains=-; dest=g13jnr.zip) | golgo13-v0.2.2-linux-x64.tar.gz |
| Hybrid Heaven | `qcat_319b6543-5d87-475f-b978-2df921388ed3` | hybrid-heaven-rom (file; ext=z64,n64,v64; contains=-; dest=-) | HybridHeaven-1.0.1-linux-x86_64.tar.gz |
| James Bond 007: Nightfire | `qcat_7e0a86cd-10d4-4818-b008-42af85802c5f` | nfopen (folder; ext=-; contains=gameinfo.txt; dest=nfopen) | nightfire-open_v7_dedicated_server_linux.tar.gz, nightfire-open_v7_game_linux.tar.gz |
| Ken's Labyrinth | `qcat_313f2c66-b2d5-46eb-975a-d4ed3aff65ad` | gamedata (folder; ext=-; contains=shared,music,images,TABLES.DAT; dest=gamedata) | kens-labyrinth-linux-386.tar.gz, kens-labyrinth-linux-amd64.tar.gz |
| Knuckles' Chaotix | `qcat_469a1cb0-76a5-4506-a139-5e52b1441a9d` | legal (file; ext=32x; contains=-; dest=-) | ChaotixRecompiled-0.15.26-linux-x64.tar.gz |
| Lufia II: Rise of the Sinistrals | `qcat_df891f73-fd33-499c-a21d-de66d363ca93` | lufia2 (file; ext=sfc; contains=-; dest=-) | Lufia2Recomp-linux-x64.tar.gz |
| Mario Golf | `qcat_d9396564-2ada-427b-9092-c945b4432093` | mariogolf64-us (file; ext=z64; contains=-; dest=roms/mariogolf64.us.z64) | MarioGolfRecompiled-v0.1.77-linux-x64.tar.gz |
| Mario Kart Arcade GP 2 | `qcat_88f61a3a-7fb2-40a8-b690-a5906ba7c2f0` | main (file; ext=dol,iso; contains=-; dest=main.dol) | OpenGP-1.0.6-linux-x64.tar.gz |
| Mario Party | `qcat_a0702d50-c529-41b5-aca0-4304720f9e69` | mario-party-rom (file; ext=z64; contains=-; dest=-) | MarioPartyRecompiled-v0.2.30-linux-x64.tar.gz |
| Mario Party 2 | `qcat_506cd36e-42eb-4d51-bb79-9e5ca9e69f8f` | mario-party-2-rom (file; ext=z64; contains=-; dest=-) | MarioParty2Recompiled-v0.2.19-linux-x64.tar.gz |
| Mario Party 3 | `qcat_0eab791c-28cc-494e-87e4-48a35039307a` | mario-party-3-rom (file; ext=z64; contains=-; dest=-) | MarioParty3Recompiled-v0.2.31-linux-x64.tar.gz |
| Midtown Madness 3 | `qcat_13b57155-da69-49b9-bfc5-c4b517b67895` | midtown-madness-3-disc-image (file; ext=iso,xiso; contains=-; dest=-) | MM3-Linux-x86_64.tar.gz |
| Monster Hunter 4 Ultimate | `qcat_da5e1313-d086-4ac7-9e58-869642138cc9` | monster-hunter-4-ultimate-usa-v1 (file; ext=cia; contains=-; dest=-); monster-hunter-4-ultimate-europe (file; ext=cia; contains=-; dest=-); code (file; ext=bin; contains=-; dest=code.bin); exheader (file; ext=bin; contains=-; dest=exheader.bin) | mh4u-port-linux.tar.gz |
| Monster Hunter Generations Ultimate | `qcat_ee5b5bd6-0516-4b24-8cc5-1a51134c3d89` | data (folder; ext=-; contains=exefs,romfs; dest=data) | Linux-MHGURecomp.0.20.5.tar.gz |
| MOTHER 3 | `qcat_2ac6191f-9a8f-4da3-bb14-bc3ab019dd46` | gba-bios (file; ext=bin; contains=-; dest=gba_bios.bin); gba-bios-2 (file; ext=bin; contains=-; dest=gba_bios.bin) | Mother3Recomp-v1.0.8-linux-x86_64.tar.gz |
| NBA Hangtime | `qcat_aedd6a76-3d23-4d84-87a1-879459d1acc0` | nba-hangtime-rom (file; ext=z64,n64,v64; contains=-; dest=-) | HangtimeRecomp-linux-x86_64-0.1.1.tar.gz |
| NBA Jam Tournament Edition | `qcat_0a45db50-c068-4fff-abd6-5249b5732818` | nbajamte (file; ext=zip; contains=-; dest=nbajamte.zip); nbajam (file; ext=zip; contains=-; dest=nbajam.zip); nbahangt (file; ext=zip; contains=-; dest=nbahangt.zip); nbamht (file; ext=zip; contains=-; dest=nbamht.zip) | NBAJamRecomp-linux-x64.tar.gz |
| Need for Speed: Hot Pursuit 2 | `qcat_d1363532-5a90-42e5-831a-297e28903a8f` | need-for-speed-hot-pursuit-2-dis (file; ext=iso; contains=-; dest=-); need-for-speed-hot-pursuit-2-dis-2 (file; ext=iso; contains=-; dest=-) | nfshp2-recomp-v0.2.0-Linux-x64.tar.gz |
| NHL '94 | `qcat_a1eb1c5b-7268-4593-a6e8-cce4c5a3cc49` | nhl-94-rom (file; ext=gen; contains=-; dest=-) | ninety-four-0.3.6-linux-x86_64.tar.gz |
| ONScripter-EN | `qcat_ab509c9d-2176-44ca-bece-0296220c9a74` | default (file; ext=ttf,ttc,otf,otc; contains=-; dest=default.ttf) | onscripter-en-20250608.Linux.x86-64.tar.gz |
| Paper Mario | `qcat_1c420a4b-c0f4-43cc-b55a-dfa9b61aef02` | paper-mario-rom (file; ext=z64; contains=-; dest=-) | PaperMarioRecompiled-v0.1.14-linux-x64.tar.gz |
| Parasite Eve | `qcat_cdd7719d-dd72-40a4-8fe6-e1b5d1b38447` | parasite-eve-usa-disc-1 (file; ext=bin,cue; contains=-; dest=Parasite Eve (USA) (Disc 1).bin) | parasite-eve-native-only-ef0f37a21-linux-x64.tar.gz |
| Perfect Dark | `qcat_54b400cf-4bc5-4a56-be48-39051ab0f7ef` | perfect-dark-usa-rev-1 (file; ext=z64; contains=-; dest=data/pd.ntsc-final.z64) | pd-dabs-mod-x86_64-linux.tar.gz |
| Power Drift | `qcat_e5a9977b-b055-443f-870a-857a89491fe7` | pdrift (file; ext=zip; contains=-; dest=roms/pdrift.zip) | LikeTheWind-1.6-linux-x86_64.tar.gz |
| Prototype | `qcat_c0e0d480-39a8-449f-9610-c79992070c7a` | prototype-disc-image (file; ext=cue; contains=-; dest=-) | openprototype-x86_64-unknown-linux-gnu.tar.gz |
| RalliSport Challenge 2 | `qcat_55624b23-972d-4f15-ab6f-c88b110a6210` | game (folder; ext=-; contains=default.xbe,Layer0,Layer1,Media,Movies; dest=game) | rsc2-v0.7.0-linux-x86_64.tar.gz |
| Rayman 2: The Great Escape | `qcat_382e3812-6b0f-4402-be1a-688786b3f5b5` | rayman2-us (file; ext=z64; contains=-; dest=roms/rayman2.us.z64) | Rayman2Recompiled-v0.1.22-linux-x64.tar.gz |
| San Francisco Rush 2049 | `qcat_39ff2268-5a65-4149-8e0a-dff74281ff85` | san-francisco-rush-2049-rom (file; ext=z64; contains=-; dest=-) | Rush2049Recompiled-v0.1.80-linux-x64.tar.gz |
| Serial Experiments Lain | `qcat_669bc1ea-c33e-48df-8ba9-069401eb69fe` | serial-experiments-lain-disc-1 (file; ext=cue,bin; contains=-; dest=-); serial-experiments-lain-disc-2 (file; ext=cue,bin; contains=-; dest=-) | Lain-linux-x86_64.tar.gz |
| Sin and Punishment | `qcat_5323cdfd-f4ce-455a-92ef-20b10c5e309b` | sin-and-punishment-rom (file; ext=z64,n64,v64; contains=-; dest=-) | SnPRecompiled-0.2.12-linux-x86_64.tar.gz |
| Sonic Riders: Zero Gravity | `qcat_f835fe08-4627-4959-ab63-2284a9af0852` | game-assets (folder; ext=-; contains=sys,files; dest=game_assets) | SR-Source-0.2.5-linux-x86_64.tar.gz |
| Soulcalibur II | `qcat_5d1c5aa1-b8b5-4380-a54b-ead8c140e8d4` | soulcalibur-ii-usa (file; ext=iso; contains=-; dest=-) | Soulcalibur2Recomp-linux-x86_64.tar.gz |
| South Park: Let's Go Tower Defense Play! | `qcat_df550c24-2645-4c93-9ab1-e19e38374908` | default (file; ext=xex; contains=-; dest=default.xex) | south-park-recomp-v1.0-linux-amd64.tar.gz |
| Spider-Man 2 | `qcat_7afcbe33-7b21-414e-9d0e-3edbccd202ce` | spider-man-2-disc-image (file; ext=iso,cci; contains=-; dest=-) | sm2port-0.2.1-linux.tar.gz |
| StarCraft 64 | `qcat_e4796b2b-7fe7-4b31-aa45-aa8c03521002` | starcraft-64-rom (file; ext=z64,v64,n64; contains=-; dest=-) | StarCraft64-0.2.0-launcher-linux-x86_64.tar.gz |
| Super Mario 64 | `qcat_1a3c80ab-0019-49db-ab0c-5daa98f89b3f` | sm64-us (file; ext=z64; contains=-; dest=sm64.n64.us.1.0.z64) | SuperMario64Recompiled-v0.1.16-linux-x64.tar.gz |
| Super Smash Bros. | `qcat_698a920d-7007-41cb-8ddd-e0fd3bd1b56c` | super-smash-bros-rom (file; ext=z64; contains=-; dest=-) | SmashBrosRecompiled-v0.1.14-linux-x64.tar.gz |
| Teenage Mutant Ninja Turtles | `qcat_f95798d6-aff8-4fe9-b7b4-1eafc303104c` | rom (folder; ext=-; contains=963-x23.j17,963-x24.k17,963-x21.j15,963-x22.k15,963e20.g13,963a28.h27,963a29.k27,963a17.h4; dest=rom) | tmnt-linux-x64.tar.gz |
| The King of Fighters '98 | `qcat_d04e1f29-1d15-476a-8004-f4fb349ee446` | kof98h (file; ext=zip; contains=-; dest=kof98h.zip); neogeo (file; ext=zip; contains=-; dest=neogeo.zip) | KOF98-Installer-linux-x64.tar.gz |
| The Legend of Zelda: Oracle of Seasons / Oracle of Ages | `qcat_29a57455-7f67-4749-818f-eab09994a538` | oracle-of-ages-us-rom (file; ext=gbc,zip; contains=-; dest=-); oracle-of-seasons-us-rom (file; ext=gbc,zip; contains=-; dest=-) | the-oracles-project-1.5.0-linux-x86_64.tar.gz |
| The New Tetris | `qcat_718ebfe9-c952-48ee-abc0-a7ddfeee2e09` | the-new-t64ris-rom (file; ext=n64; contains=-; dest=-); the-new-t64ris-rom-2 (file; ext=n64; contains=-; dest=-) | TheNewTiptris-linux-x86_64.tar.gz |
| The Simpsons Arcade | `qcat_6c7a61c1-d3a5-47d6-bf74-8ca79d43a223` | simpsons (file; ext=zip; contains=-; dest=simpsons.zip) | simpsons-linux-x64.tar.gz |
| The Suffering | `qcat_a02aa302-b845-48a7-818d-636e27db7f55` | xiso (file; ext=iso; contains=-; dest=.xiso.iso) | TheSuffering-Recomp-v1.6.1-linux-x86_64.tar.gz |
| Tony Hawk's Pro Skater | `qcat_3628bfde-fd60-4757-8045-3f969f9f82ab` | thps1 (file; ext=bin; contains=-; dest=thps1.bin) | thps-linux-x64-1.4.0.tar.gz, thps-linux-x86-1.4.0.tar.gz |
| True Crime: New York City | `qcat_d779d65e-8aa4-4f8c-bc03-3a80e9fe8a45` | assets (folder; ext=-; contains=default.xbe; dest=assets) | TrueCrimeNYC-linux-x86_64.tar.gz |
| Turok 2: Seeds of Evil | `qcat_90bd0b33-5a82-4aae-9149-e1afc1312611` | turok2-us (file; ext=z64; contains=-; dest=roms/turok2.us.z64) | Turok2Recompiled-v0.2.30-linux-x64.tar.gz |
| Turok 3: Shadow of Oblivion | `qcat_9b5f085e-04e1-4599-8c48-41fdd15434c1` | turok-3-shadow-of-oblivion-rom (file; ext=z64; contains=-; dest=-) | Turok3Recompiled-v0.2.13-linux-x64.tar.gz |
| Turok: Dinosaur Hunter | `qcat_4de286c2-40b0-4c5f-960c-e5a66fbf716f` | turok1-us-recomp (file; ext=z64; contains=-; dest=roms/turok1.us.recomp.z64) | TurokRecompiled-v0.2.13-linux-x64.tar.gz |
| Turok: Rage Wars | `qcat_afb0b952-0ddc-4a04-be0d-55c2b64976fe` | turok-rage-wars-usa-rom (file; ext=n64,z64,v64; contains=-; dest=-) | PaxDino-0.1.9-beta-linux.tar.gz |
| Wave Race 64 | `qcat_82b2751e-b82f-459a-b1c2-d852a9cd5264` | wave-race-64-usa-rev-a-rom (file; ext=z64; contains=-; dest=-) | WaveRace64Recomp-1.0.2-linux-x86_64.tar.gz |
| Yoshi's Story | `qcat_95c18d2a-5148-40b2-9475-e3f127a7cb1b` | yoshi-s-story-rom (file; ext=z64,n64,v64; contains=-; dest=-) | DinoTale-0.1.9-linux.tar.gz |
| Zoids Saga | `qcat_30518c8f-e6ce-4227-af23-e64aa3ad6ba1` | revisions (file; ext=md; contains=-; dest=docs/formats/revisions.md) | re-zoids-saga-v0.8.0-linux-x86_64.tar.gz |

| The Elder Scrolls Adventures: Redguard | `qcat_8e91c4df-db8a-4153-8a4a-2a42eef62b76` | redguard (folder; ext=-; contains=RGFX.EXE,maps,fxart; dest=Redguard) | cyrus-raytracing-x86_64-unknown-linux-gnu.tar.gz, cyrus-viewer-x86_64-unknown-linux-gnu.tar.gz |
### Check — needs a recipe change (1)

| Entry | Catalog id | Required slots | Chosen Linux asset |
| --- | --- | --- | --- |
| MX Unleashed | `qcat_12a33d1d-1205-47b9-bc8a-f2f2a3766d53` | openmx (file; ext=exe,iso; contains=-; dest=openmx.exe) | openmx-linux-x86_64.tar.gz |


**MX Unleashed** stays blocked: the Linux build is documented on the release page (`./openmx <iso>`),
but the upstream recipe copies the supplied file to `openmx.exe` instead of passing the ISO as an
argument. Fixing it needs a per-platform recipe slot or an overlay slot that does not break Windows.
### Resolved during this review

**The Binding of Isaac** (`qcat_eafbde51-ba43-47ea-b23c-795f3494daa8`) is marked reviewed and names
its Linux launcher in the overlay. The official download table confirms the Linux build is
`IsaacRecomp_Linux64.tar.gz` containing `isaac` (not an `.exe`), while `Isaac.exe` from the
player's Steam copy is required game data and is never executed on Linux:

| Platform | File | Contents |
| --- | --- | --- |
| Windows (64-bit) | `IsaacRecomp_Win64.zip` | `IsaacRecomp.exe`, `SDL2.dll`, `mods/`, `saves/`, `tools/` |
| Linux (64-bit) | `IsaacRecomp_Linux64.tar.gz` | `isaac`, `mods/`, `saves/`, `tools/` (needs SDL2) |
| Android | `IsaacRecomp.apk` | install over the old one |

The upstream recipe names no Linux launcher, so the overlay sets `launcher = { linux = "isaac" }`;
the Windows path keeps the upstream `IsaacRecomp.exe`.


**Gothic 3: The Beginning** (`qcat_fa81f166-0deb-40af-b276-33f554ddf267`) is marked reviewed. The
only slot is the original J2ME JAR (`Gothic3-TheBeginning_s40v3a.jar`), pinned by SHA-256 and passed
with `--jar`; it is game data for the Java runtime the release bundles, not a program to run. The
Linux tar extracts `Gothic3/` and the README names the portable app image `Gothic3/bin/Gothic3`,
which the overlay uses as the launcher.


**FINAL FANTASY XIII** (`qcat_74586f54-5719-4dc8-9205-b74b0d053fe0`) is marked reviewed after task 2.13.
The Linux asset is the bare `WhiteRecompLauncher_linux` executable (no extension, architecture
`unknown`); the recipe's only slot is the player's own Steam game folder, which the launcher reads as
data. Task 2.12 keeps the ARM64 asset from being chosen on x86_64.


**Sonic Adventure 2: Battle** (`qcat_d8b8b7e6-1d62-4884-b474-8ee08ffb5aa1`) is marked reviewed. The
release page (not the README) documents the Linux tarball and `SA2BLauncher` for x86-64/glibc 2.34+;
the recipe's USA disc image is data. The overlay names the launcher.

**Gunman's Proof** (`qcat_c482168e-bceb-45b9-acd8-94d5408b8e6e`) is marked reviewed. The release page
lists the Linux build (x86-64, glibc 2.39+, OpenGL) and the ROM slot is data read by the launcher.

### Also blocked by the architecture gap (task 2.12)

- Bloodborne

