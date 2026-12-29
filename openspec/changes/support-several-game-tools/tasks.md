# Tasks

## 1. Rules for each tool

- [x] 1.1 Add the fields of design D1 to `GameTool` with the values of OptiScaler, move the DLL names from `PROXY_DLLS` to the tool and `ToolCatalogItem`; the present tests of `gn.engine` pass without a change of behaviour
- [x] 1.2 Leave out releases by `package_start` and files by `skipped_folders`; test with a release list that has `RTXMFG-…` and `MFGUnlocker-…`, and with a package that has the folder for games without DLSS
- [x] 1.3 Add the new titles with anti-cheat; test that each one matches and that "Grand Theft Auto VI" does not

## 2. Safe installs of several tools

- [x] 2.1 Refuse a place that another record has (`NameInUse`); test two tools with one name, another case of the name, and two entries with one folder
- [x] 2.2 Test that two tools with different names leave the folder as it was, in both orders of removal and after an update of each
- [x] 2.3 Add `wide_only` with its code; test that the refusal changes no file
- [x] 2.4 Test that OptiScaler and MFG Unlocker ask for the same anti-cheat confirmation, and that each goes on after it
- [x] 2.5 Compare the main library after the files are placed (`LibraryBlocked`); test that a missing library gives the folder back

## 3. Engine and MFG Unlocker

- [x] 3.1 Select a tool with its own channel, name and version, and open on an installed tool; test each reset of design D6 and the fallback from Nightly
- [x] 3.2 Add MFG Unlocker to the list; test its values and an installation from a small package with the form of v1.8.2

## 4. Linux

- [x] 4.1 Measure with a real Proton which of the new names (`dinput8`, `d3d11`, `xinput9_1_0`, `dsound`) load from the game folder with and without the override, and that `PROTON_NVIDIA_NVCUDA=1` does no harm on AMD; record it in `docs/linux-verification.md` and correct `needs_override` when it differs
- [x] 4.2 Join libraries and variables of all tools for a start in `gn.proton` and `gn.engine`; test that a variable of the user wins
- [x] 4.3 Join them in the launch options; test one tool, two tools, `dxgi` with and without variables, and a store without a form
- [x] 4.4 Update `docs/proton.md`; its table has every name and the variable

## 5. Screens

- [x] 5.1 Add the list of tools, the hidden channel, the names of the tool, the experimental mark and the name conflict to the window; tests in `gn.views` for each
- [x] 5.2 Show the experimental mark in the Tools panel of Settings, and test it with two tools
- [x] 5.3 Add the texts in English and Portuguese, and the kind and icon for frame generation; `scripts/gnb texts --check` and `scripts/gnb icons --check` pass
- [x] 5.4 Add MFG Unlocker, two tools in one game and a name conflict to `gn.mock`; look at each state in `gn.demo` at the smallest window size
- [x] 5.5 Update `README.md`, `README.pt-BR.md`, `docs/development.md` and `docs/privacy.md`, and add a note in `.changeset` with `release: minor`
- [x] 5.6 Show one card for each tool, with its actions and closed options in it, and keep the program of an installed tool; tests in `gn.views` and `gn.engine`

## 6. Integration checks

- [x] 6.1 Full tests of `gn.engine`, `gn.views` and `gn.proton`, and `scripts/gnb check gamenode`
- [x] 6.2 On Linux, install the real v1.8.2 package with the engine, see that the library loads in Proton, and remove it with the folder as before; record it in `docs/linux-verification.md`
- [ ] 6.3 On native Windows, do the same with a 64-bit program and with Windows Defender on; record it in `docs/windows-verification.md`
- [x] 6.4 Record frame generation with an RTX 20, 30 or 40 card in a game with DLSS Frame Generation, or write in both records that it was not verified

## Workflow follow-up

- Archive `add-game-tools-on-linux` before this change, because the launch options here add to its requirement.
