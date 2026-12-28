# Design

## Context

OptiScaler is a library beside the game with the name of a library of Windows. On Linux, Wine chooses between that file and its own.
A test with Proton Experimental 11.0-100 on 2026-12-28 gave: `dxgi` and `d3d12` come from the folder of the game without a setting, because the script of Proton asks for
native files for them; `winmm`, `version`, `dbghelp`, `wininet` and `winhttp` come from Wine until `WINEDLLOVERRIDES` has them as `n,b`.

## Decisions

### D1. The app sets the override only where it starts the game

A DRM-free game starts through umu with our environment. The worker reads the record of the tool at each start and adds the library. The value of the user stays in front, and a library that the user names is not added.

For a game of a store, the window shows the text for the launch options. *Rejected:* writing the launch options of Steam. They are in
`localconfig.vdf`, which Steam writes while it runs. *Rejected:* an override in the registry of the prefix. The prefix may not exist yet, Wine writes the file when it ends, and the removal would need its own undo record.

### D2. The store says how its launch options look

The engine has no store name. The manifest field `launch_options` has the form, such as `{variables} %command%`.

### D3. A running game is found by its open files

`/proc/<pid>/exe` of a Windows program is the loader of Wine, so the present check sees nothing. For a process with the name of such a loader, the check reads `/proc/<pid>/maps`, where the
program has its real path. The first argument has a Windows path, whose drive letters differ between prefixes.

### D4. Names take the case that the folder has

Wine takes `DXGI.dll` and `dxgi.dll` as one file, and Linux as two. Before the copy of the original, each part of a place gets the name that the folder already has without regard to case.

### D5. Native games

A game with `execution` equal to `native` gets no offer. When that is not known, the offer is there, and a folder without a Windows program says so. A tool that is installed can always be removed.
