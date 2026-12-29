# Design

## Context

See proposal.md for the motivation. What the code does today:

- `game_tools()` in `packages/engine/toolrules.blood` is the list. Cache, releases and records are already kept for each tool.
- `open_tools` takes `game_tools()[0]`. `ToolInput.SelectTool` exists, but no screen sends it, and it keeps the channel, name and confirmation of the tool before.
- `install` looks only at the record of the same tool. With two tools as `dxgi.dll`, the second keeps the library of the first as if it were a file of the game. Removing the first then
  deletes the second, and removing the second brings the first back without a record.
- `gn.contract.PROXY_DLLS` is one list for all tools.
- The launch options have only the name that is selected in the window. The start of a DRM-free game already takes the names of every record.

What MFG Unlocker v1.8.2 is, from its package and guides on 2026-12-28:

- `MFGUnlocker-v1.8.2.zip` has `MFGUnlocker.dll` and the folder `Only for games without DLSS`. GitHub publishes a SHA-256 for it. There is no Nightly.
- Packages up to 1.4.2 have other names (`RTXMFG-…`, `RTX40MFG-…`) and other main libraries.
- The guide says to try `version.dll`, then `winmm.dll`, and never to replace a DLL that the game or a mod uses. The mod does not load the replaced file.
- It is only for 64-bit games and "not supported in games with anti-cheat". An issue reports a ban in Call of Duty.
- Beside OptiScaler, the guide wants it as a plugin of OptiScaler 10, and says that 0.9.x is not supported. The Stable channel of OptiScaler is 0.9.5.
- It writes its settings and logs in the folder `MFG-Unlocker` beside the program while the game runs.

## Goals / Non-Goals

**Goals:**

- A tool stays one value in the list: differences are data, not conditions with the name of a tool.
- A removal gives back the game folder in any order of installs and removals.

**Non-Goals:**

- Tools as plugins, or a list of tools from the network.
- A new way of placing files, such as a tool inside the folder of another tool.

## Decisions

### D1. The differences are fields of `GameTool`

New fields, with the values for the two tools:

| Field | OptiScaler | MFG Unlocker |
|---|---|---|
| `proxies`, the first is the default | the present seven, `dxgi` first | `version`, `winmm`, `dinput8`, `winhttp`, `dxgi`, `d3d12`, `d3d11`, `xinput9_1_0`, `dsound` |
| `nightly` | its repository | empty |
| `package_start` | empty | `MFGUnlocker-` |
| `skipped_folders` | none | `Only for games without DLSS` |
| `wide_only` | no | yes |
| `variables` | none | `PROTON_NVIDIA_NVCUDA=1` |
| `experimental` | no | yes |
| `kept_folder` | none | `MFG-Unlocker` |

`ToolCatalogItem` carries what the window needs: the names, whether there is Nightly, `experimental` and `kept_folder`. `PROXY_DLLS` goes away. A release whose package does not have
`package_start` is not offered, so an old version cannot fail after its download.

*Rejected:* a manifest file or a plugin for each tool. Two tools do not pay for a new format.

### D2. A place belongs to one tool

Before the first change, the worker compares each place of the plan with the files of every other record, by full path and without regard to case. A match fails with the new code `NameInUse` and
the name of the other tool. Full paths also find two entries that share one folder. A folder that several tools use goes with the last one. A place of the same record stays an update.

A file that no tool installed is handled as today for every tool: it is copied, replaced, and put back by the removal.

*Rejected:* a stack of copies that puts tools over each other. Wine and Windows load only one file with that name, so the lower tool would not work.

The check is in the worker because the folder can change after the window opened. The engine also disables Install when a record already shows the conflict.

### D3. Nothing else keeps tools apart

OptiScaler as `dxgi.dll` and MFG Unlocker as `version.dll` can be in one game. The guide of the mod describes the pair as a plugin of OptiScaler 10, but its release notes also name fixes for use beside OptiScaler.
The app does not decide this for the user.

*Rejected:* a list of tools that exclude each other. It would stop pairs that have no conflict of files.

### D4. One anti-cheat rule for all tools

Each tool uses the present warning, evidence and confirmation, in the engine and in the worker. The confirmation is for one tool, so a new selection clears it.
The list of titles gets Battlefield 6, Forza Horizon 6, Gears of War: E-Day, Grand Theft Auto V Enhanced and Zenless Zone Zero, which the guide of the mod names. It applies to every tool.

*Rejected:* a refusal without a way out for MFG Unlocker. The same warning would then mean two things in one window.

The folder check stops at 10,000 names and six levels, so "nothing found" is not a proof. The text of MFG Unlocker therefore always says that it is not for online games.

### D5. What Linux needs is joined over the tools of a game

One function takes the records of the entry and the selection in the window, and gives the libraries and the variables. The start of a DRM-free game uses only installed records; the launch options use both.

- Libraries go in one `WINEDLLOVERRIDES`, such as `version,winmm=n,b`.
- Variables go before it. In a DRM-free game, a variable of the user with the same name wins.
- Only `dxgi`, `d3d12`, `d3d11` and `dinput8` need no override. Task 4.1 measured this with Proton Experimental and Proton-CachyOS; `xinput9_1_0` and `dsound` need one.

`PROTON_NVIDIA_NVCUDA=1` comes from reports of users of the mod, not from its guide. In the scripts on the development computer, Proton-CachyOS reads it and Valve's Proton Experimental does not know it.
It is sent without a check of the graphics card. Task 4.1 confirms that it does no harm on AMD.

This adds to `add-game-tools-on-linux`, whose delta says that `dxgi` shows no launch options. That stays true for a tool without variables. That change must be archived first.

### D6. The window

The window has one card for each tool, and one card is open. The top of a card has the name, `Experimental` when it is, what the tool does, and its state. The open card has everything about its tool: warnings, actions and options.
The window opens on an installed tool, or else on the first one. A game that cannot take tools any more shows only its installed tools, to remove them.

- *No radio marks.* A radio mark says that a game takes one tool, but it can have several.
- *The actions are in the card.* A footer of the window with *Uninstall* and *Update* does not say which tool it changes. The window closes with its X or Escape.
- *The button says what it does:* Install, Update to a version, Change to a version, Apply changes, or Reinstall. Reinstall is not a primary button, because nothing is left to do. With a newer version, one click updates.
- *Options* has the channel, version, DLL name, program and reset. It is closed at first, with the DLL name and program beside its title, because the defaults are right for most people. It opens by itself for a name conflict or a missing program. It is below the actions, so that they do not move.
- *The launch options* are shown when the open tool is installed, because that is when the user needs them.

*Rejected:* a list above one form. It showed the name and state twice, and put the technical fields before the action. *Rejected:* a list at the side. Two tools do not need it, and the smallest window has little room.

The anti-cheat warning is directly under the top of the open card.

A new selection sets the channel, name and version from the record of that tool or from its defaults, and clears the confirmation, the reset option and an old error. An installed tool shows the program that it is beside, so that an update does not move it; for another tool the chosen program stays.
While work runs, the list is off.

The default channel Nightly falls back to Stable for a tool without Nightly.

### D7. Security software

After the files are placed, the worker compares the main library with the package. When it is gone or different, the present undo runs and the code is `LibraryBlocked`. Windows Defender has marked a release of the mod as a trojan,
and the author calls it a false positive. The text says what happened and never tells the user to turn protection off. A file that is removed later is not found by this check.

### D8. What stays after a removal

The folder `MFG-Unlocker` is made by the game while it runs and has the settings of the user. It is not in the record, so it stays, as its guide advises. The window says so for this tool.

## Risks / Trade-offs

- [A ban] → The warning, the confirmation, more titles, and the text about online games. The user can still go on, and unknown anti-cheat gives no warning.
- [OptiScaler and MFG Unlocker disturb each other in a game] → Each can be removed alone, in any order, and the folder stays right.
- [A mod that is not from GameNode has the DLL name, and stops working while the tool replaces it] → The file is copied first and comes back with the removal; another name can be chosen.
- [Antivirus alarms make people blame GameNode] → Only the published file with an equal SHA-256 is used; the source is linked; the text of D7.
- [The mod changes fast and can rename its package] → A package with another name is not offered. The window then says that there are no versions, and an installed tool can still be removed.
- [It does not start with the default name in every game] → The names can be changed, and the window tells the user to try the next one.
- [No NVIDIA card on the development computer, which has an AMD card] → Tests prove the files, the variables and that the library loads. Frame generation on RTX 20, 30 or 40 stays "not verified" until a person with such a card records it.

## Migration Plan

Nothing to migrate. Records of OptiScaler keep their form. A version of the app before this one shows a record of MFG Unlocker by its id and can remove it if it is the selected tool, which the old window cannot do: after a
downgrade the user removes it by hand or updates again.
