# Linux port blocks — 2026-11-29 (after the review-gate removal and format work)

Computed from the stored catalog, the bundled overlay and each verified release’s assets,
mirroring the Linux availability rules: format, host architecture, checksum and the
console-extractor capability. Recipes no longer need a per-recipe review (task 2.14).

## Summary

| Result | Entries |
| --- | ---: |
| native | 1080 |
| noLinuxAsset | 90 |
| installerOnly | 19 |
| noHostArchitecture | 10 |
| missingAsset | 7 |
| noVerifiedRelease | 3 |
| windowsOnly (by design) | 893 |
| **Linux-capable blocked** | **129** |

This table compares each entry with the release the catalog marks as verified. It does not count
the one-time fallback builds in [`ports/fallback-releases.toml`](../ports/fallback-releases.toml):
61 of these entries have a stable Linux build there, including 57 of the 90 with no Linux asset in
the verified release. Those entries can install after the user accepts the unverified
release in the setup. The catalog's verified release wins again as soon as it has an installable
Linux asset.

## No Linux asset in the verified release (90)

- Afro Samurai (`qcat_02a908cf-341a-4e32-a043-6167d7ff96f4`)
- Aidyn Chronicles: The First Mage (`qcat_bf45fc02-8c65-47cc-9332-c8037feb03c4`)
- Aliens vs Predator Classic (`qcat_ea0044cb-bbf7-43cf-881e-531b652dc03a`)
- Alone in the Dark (`qcat_d37b49fc-c5ce-44ec-862b-fa727e7f1414`)
- Area 51 (`qcat_185afdb8-98db-45a9-9724-14e9681f6524`)
- Astro Bot (`qcat_fee39b0e-f110-472d-a917-719a4bc21f2d`)
- Battle Arena Toshinden (`qcat_0dc03a94-7d7d-4b86-8f2d-dba47182e51e`)
- Bayonetta 2 (`qcat_72249ddb-a416-49b1-a28d-c0ddf9f98f9a`)
- Bejeweled Blitz Live (`qcat_4b34ac49-ee4a-45e6-96a8-c2de75d78fe9`)
- Bloodborne (`qcat_452d124c-25a8-441b-8bc2-3683b0693d7f`)
- bsnes (`qcat_f4b1cbf4-44be-432c-bfc7-223b3af05b44`)
- Castlevania: Curse of Darkness (`qcat_af9b5095-c683-4f4b-bf50-88753e7c8acd`)
- Castlevania: Curse of Darkness (`qcat_876b77aa-b1eb-43ad-8e21-bf7ef7674463`)
- Castlevania: Curse of Darkness (`qcat_45a4a334-cec0-4334-bf2b-2742561918c0`)
- ChuChu Rocket! (`qcat_b2d9715b-9a48-483d-b246-6b9ca3cfb9d3`)
- Cortex Command Community Project (`qcat_846930af-d089-4b84-ac1d-42b1c3912972`)
- Covert Action (`qcat_3a17966d-f3b3-4a14-8444-8614bb6a3405`)
- Crash: Mind over Mutant (`qcat_8e9e663a-74a8-40c9-ac98-372ce1f2c35e`)
- Deus Ex (`qcat_f325c831-b5a4-4614-b469-7af5da263f84`)
- Discord Times (`qcat_faf4a37f-4814-4e1a-b7bd-d911cd818a14`)
- Doom (`qcat_ea61b600-15c5-4782-a73f-fbcf7cb34448`)
- Doom 64 (`qcat_ad0e127f-611b-4eeb-b539-1c6231a66de4`)
- Dr. Mario (`qcat_c082b5f5-867c-4083-b82b-ff886555120c`)
- Dune II (`qcat_b7e49fa0-1527-4843-b323-73bc284fe3fa`)
- EarthBound (`qcat_3291d645-97a2-477e-a783-dc36e8eea488`)
- Enchanted Arms (`qcat_b731dda9-a7fd-4722-974d-dd6fc814f70f`)
- Fighting Vipers (`qcat_7dfd5af3-24d9-4f48-868e-f70ecc79a062`)
- Final Fantasy III (`qcat_54420999-6434-4c85-be10-44513e2d491c`)
- Fire Emblem: Awakening (`qcat_29a812c4-4c4e-4aba-851f-c3c792e3309a`)
- Future Cop: L.A.P.D. (`qcat_d8a3a9f5-9647-4249-8ca0-45f29c947fb6`)
- Gears of War 2 (`qcat_7f841eeb-5a71-4f06-aaa6-6318120eed44`)
- Grand Theft Auto III (`qcat_ba02d025-baad-4395-9537-8f24ff30c34c`)
- Gravity Rush Remastered / Gravity Rush 2 (`qcat_94779e01-5c49-45f4-a23e-56a9311d3150`)
- Hard Corps: Uprising (`qcat_f6b670b5-1049-4870-99c0-9a02e2fc13f3`)
- Harvest Moon: Magical Melody (`qcat_701788a9-4426-4234-a642-26c4a457738a`)
- inFAMOUS Second Son (`qcat_0298db4c-110c-4238-bed9-d305aa2f1a72`)
- James Pond 2: Codename RoboCod (`qcat_40a724ff-67db-45e6-bfa2-edb660d5c1ff`)
- Jedi Academy (`qcat_58a0c995-d123-4a8c-a00d-42831196a3d8`)
- Lagoon (`qcat_a0efea31-b323-40ad-88b9-69c0b9e2fdcc`)
- Larn (`qcat_7caf3612-b4fd-4407-a59a-60b923ecca60`)
- Marble Marcher (`qcat_9d58508c-e326-4976-af6b-78a4961d59b4`)
- Mario Kart 8 Deluxe (`qcat_7c6914c9-d49c-4a45-8947-49e39da4aab2`)
- Mario's Tennis (`qcat_2da8f8a5-2adc-4f17-ae0f-3b80f722260d`)
- Marvel vs. Capcom 2: New Age of Heroes (`qcat_060b9f01-6e85-4f11-8b33-ac50c7c541e8`)
- Midnight Club 3: DUB Edition Remix (`qcat_7d8bd192-a38f-4431-a8f5-e317d6a49d7c`)
- MLB Power Pros 2008 (`qcat_b1019d03-02db-47a8-b57b-079d4826c48c`)
- Monster Hunter Tri (`qcat_04e767da-a393-43ac-99c1-9eb4c3ee8008`)
- Naruto: Clash of Ninja (`qcat_df6298fc-5ab4-4ac6-9898-42ea3abc22f8`)
- NHL 19 (`qcat_1dbccef1-3001-494e-beeb-fc01a3a1d898`)
- NHL 21 (`qcat_414a5419-b614-4ee2-8089-d1c19a5df516`)
- Panzer Dragoon Orta (`qcat_a10036ae-e5f6-46ea-9ecb-53391c317a8b`)
- PlayStation 1 (`qcat_dd6f6008-d0ba-44d4-a8a7-e6a026c73bdb`)
- Pokopia (`qcat_7833c8f8-6c7a-4d93-ad3d-bb988a8afbe7`)
- Pokémon Legends: Z-A (`qcat_d4682998-f1be-47ff-8300-e1892bbf58dc`)
- PokéPark 2: Wonders Beyond (`qcat_0e4af8d3-06d1-4e08-bb18-213d1e4ab65c`)
- Ratchet & Clank (`qcat_df613be0-49a8-4ff5-81a2-03e1fc017246`)
- Rayman 3 HD (`qcat_17477eab-6277-4bd9-b7a5-ea3d614755a1`)
- Raze (`qcat_5c71fc07-9755-4654-9d74-be373110090f`)
- RC Revenge Pro (`qcat_c86bd191-7e13-45f4-9722-bc9936e0a422`)
- Red Eclipse (`qcat_bdcd5459-1460-48be-8c1a-bd555764a0ca`)
- Resident Evil: The Umbrella Chronicles (`qcat_3fdc8daf-1eea-4365-8129-d7984625d8e2`)
- Ridge Racer 6 (`qcat_1cf23775-44e0-4fc2-948c-a271fc8c04e1`)
- ROTA: Bend Gravity (`qcat_f1e532d9-e34e-4fc2-b942-0f247bb31a15`)
- Sneak King, Big Bumpin', PocketBike Racer (`qcat_c61d10a9-7494-4f7d-82da-b3728bbe3fab`)
- Sonic Riders (`qcat_b99f53f0-55be-486b-934a-7f394e0d30e6`)
- Sonic the Hedgehog 2 (`qcat_7141a3c2-c0f8-4e51-8af6-064adb39b18c`)
- SSX (`qcat_3b1b0ccb-0c35-4eeb-a8d7-3c170d013f3d`)
- Star Wars Battlefront: Renegade Squadron (`qcat_7a0b0440-a537-4caa-9a29-fca601617582`)
- Street Fighter Alpha 2 (`qcat_dab53aa9-3d4c-4765-a692-9c5b93deae74`)
- Street Fighter III: 3rd Strike (`qcat_9c19bd29-38e9-424e-abe3-25e4bfa04305`)
- Super Mario All-Stars (`qcat_a5bbc09c-f331-4be2-a4fc-74b65c3bf3f7`)
- Super Mario Bros. (`qcat_4fee0fbd-2a6a-4d1c-af1b-9c415b6c2195`)
- Super Mario Odyssey (`qcat_ca1777e5-7fef-4f53-8c1d-0e43ee2ee673`)
- Super Mario Odyssey (`qcat_c5d8f1e7-9139-42d5-91a2-4e2a19886fe0`)
- Super Mario RPG: Legend of the Seven Stars (`qcat_14feee41-2caa-42de-8c8c-b7ae3fdbe841`)
- Super Smash Bros. Melee (`qcat_4c4f516b-ae93-422a-9738-e06e7d84bb2e`)
- Super Smash Bros. Ultimate (`qcat_f7a125e3-fe89-4216-8d15-ab19b13e0b97`)
- Tactics Ogre: The Knight of Lodis (`qcat_877bf780-27c4-4973-8a53-f19c0e299f32`)
- The Legend of Zelda (`qcat_5ee12d9e-58ea-4dd6-91ef-abae8d709a24`)
- The Legend of Zelda: A Link Between Worlds (`qcat_835878e0-3edf-47c9-8196-c0b20d612498`)
- The Legend of Zelda: A Link to the Past (`qcat_bb1ccdd0-0484-4d5d-a8b8-de2322ec5a07`)
- The Legend of Zelda: Ocarina of Time (`qcat_5c3415d2-3db5-41ef-aeaa-9f9a53207563`)
- The Legend of Zelda: Tears of the Kingdom (`qcat_ca3f3875-daa5-47c3-839a-d07757d3e934`)
- Tokyo Mirage Sessions #FE Encore (`qcat_e9d3da95-bba0-48f5-8b34-2716b5048df3`)
- Transformers (`qcat_0fa89c63-ca7e-499f-a407-7449c653f88c`)
- Ultima Online (`qcat_b116fb3c-f66f-4af5-a8eb-af59d1308400`)
- War of the Monsters (`qcat_9e43a398-2678-4eba-8587-3f5bd19629ed`)
- WipEout Omega Collection (`qcat_75d4d051-4fa5-4bfa-bb0a-15544c2eb48d`)
- Worms Armageddon (`qcat_f64c4393-8cbb-462f-ad66-209c0a143d53`)
- Yoshi (`qcat_e635935d-58fc-4933-b1c2-7b47aafd857b`)

## Linux asset in a format the installer cannot use (19)

Formats: flatpak (9), rpm (2), 10a (1), x11 (1), elf (1), patcher-linux-x64 (1), lz (1), 6-linux-x86_64 (1), rar (1), 400+steam-x86_64-linux-gnu (1)

| Entry | Catalog id | Format | File |
| --- | --- | --- | --- |
| Catapult | `qcat_4f66f7b6-fb2c-4a3f-8183-6d479c68bd4b` | 10a | catapult-linux-x64-26.10a |
| Cave Story | `qcat_946a441e-2fb8-4e41-b422-ff3b5bddc095` | elf | doukutsu-rs_linux_1.0.0.x86_64.elf |
| Command & Conquer: Generals | `qcat_21d1cb65-5625-4e06-8257-e3547ea6a7ea` | flatpak | Linux-GeneralsX.flatpak |
| Cow's Revenge | `qcat_a9909d51-f4d7-4c37-ad2d-c8a393ec9dd6` | x11 | Cow.s.Revenge.-.GNU.Linux.X11 |
| DOOM | `qcat_c96e04e3-1e04-43ab-b177-7c845d6618c4` | flatpak | odamex-linux-x86_64-12.3.0.flatpak |
| Final Fantasy IX | `qcat_b93e44d0-0711-48a8-b567-67666f308773` | patcher-linux-x64 | Memoria.Patcher-linux-x64 |
| Go Go Ackman | `qcat_7766a916-4e15-4b41-b3ac-19bc633b5226` | flatpak | GoGoAckmanRecompiled-1.0.1-Linux-x86_64.flatpak |
| Gran Turismo 2 | `qcat_e7c65eaa-627a-46e6-9974-6bab73771775` | flatpak | GT2-1.0.0-linux-x86_64.flatpak |
| Lightspark | `qcat_2863dd80-bbe8-4a7a-8c84-c965f4455a9c` | flatpak | lightspark-v0.10.0.flatpak |
| Machines: Wired For War | `qcat_2f51f72f-6771-4c56-b987-f70713f75c7b` | flatpak | machines-wfw-20260902.flatpak |
| Marathon | `qcat_8dc5b613-1edc-4728-903a-27905cd0ec58` | flatpak | AlephOne-20260930.flatpak |
| Operation Body Count | `qcat_18674f4c-43bd-4a61-8baa-2994cb4e4b6c` | 6-linux-x86_64 | OBCR-Setup-1.0.0-beta.6-linux-x86_64 |
| Pokemon Mystery Dungeon: Red Rescue Team | `qcat_9c48d97f-2c62-47d5-a12e-890138da4366` | flatpak | PMDRedRescueTeamRecomp-linux-x86_64-v0.1.0-beta.5.flatpak |
| Signus: The Artefact Wars | `qcat_cf8f1dab-5d68-4e59-9499-2e031d77814d` | rpm | signus-1.96.1-0.x86_64.rpm |
| Starbound | `qcat_ebf0c638-e943-463b-a3ac-4819350cba17` | lz | OpenStarbound-Linux-ARM-Clang-Client.tar.lz |
| Super Mario World | `qcat_631579de-4dae-49ac-a92d-8d966c6907a5` | rar | SMW.Remastered+.Linux.Untested.rar |
| The Powder Toy | `qcat_a445c029-072b-425b-b58c-647d2b927f68` | 400+steam-x86_64-linux-gnu | powder-v100.1.400+steam-x86_64-linux-gnu |
| Theme Park World | `qcat_f77b95e1-ed8b-4e4b-a29b-7355fac2596b` | flatpak | STP-TPW-Launcher-0.6.3-linux-x86_64.flatpak |
| Z | `qcat_7b9ac9eb-ebd6-4dea-b3cc-7aecdadcb435` | rpm | z-remake-1.0.0-1.202610111213.fc44.x86_64.rpm |

## No build for this host architecture (10)

- Bloodborne (`qcat_d679d61e-948a-4196-8c54-6fbd87875614`)
- FIFA Street (`qcat_bc30b26d-ad11-4a78-973a-0c85b461c7bb`)
- Forza Horizon (`qcat_e0cbc9d0-4184-4e00-8287-fa3b95b73f43`)
- Forza Horizon 1: ReImagined (`qcat_e7065869-f6a0-4d5e-8cc6-fff581b09c07`)
- Forza Horizon 2 (`qcat_155fe6e5-d244-4d29-84b8-2f5552f42dcf`)
- Lemmings (`qcat_e785cc03-32b6-4c6e-9d96-c743de7a7e37`)
- Midtown Madness 3 (`qcat_e20898d0-b30d-4a7b-b53e-4b963ed9117b`)
- Monster Hunter 4 Ultimate (`qcat_06ea6eab-567a-413e-9543-b9a6391dddc0`)
- Saints Row (`qcat_69ddcd1a-d999-4261-b1d1-16a5dedb825e`)
- Uncharted: The Nathan Drake Collection (`qcat_f7f20898-9c78-45e5-9792-8b1e29ac8cb6`)

## Asset has no usable checksum (7)

- Commander Keen (`qcat_cec77283-4ac6-4879-9d6c-75158cabd304`)
- Freelancer (`qcat_36deffa2-ecf9-4ab6-b976-c19e14837a31`)
- Pokémon Legends: Arceus (`qcat_d8857ae1-914f-4244-8026-132c48be357a`)
- Punch-Out!! (`qcat_d00d99a0-197f-4807-b565-ca3ea528953c`)
- Ratchet & Clank (`qcat_8160ef1c-f3b4-4555-a2d6-4b9341523c06`)
- StepMania (`qcat_be96eefc-a0d5-450f-82f6-b2f3c06bdb4a`)
- valoren (`qcat_6a8d20bd-e46a-4561-af44-7c1a3fa059df`)

## No verified release (3)

- Might and Magic VII: For Blood and Honor (`qcat_1a396205-b7d5-489a-8215-bb0622f7e507`)
- Unreal Engine 1 (`qcat_3acf3af1-c4b4-4b46-888a-54848ea52b3e`)
- Zoo Tycoon 2 (`qcat_4361804e-4078-4885-be01-96b2ec4c3a22`)

## Windows-only entries (by design)

893 entries declare Windows only and are listed on Linux as blocked; use the catalog’s “Windows-only” filter.
