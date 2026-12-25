# Design

## Context

`Compat.fields` takes the system of a game from the first source that has one (`packages/plugin_steam/compat.blood:159-189`):
the `src` of `compat.vdf`, the chosen tool, the installed depots, and what the app declares. The record of `compat.vdf` is
dropped only when it does not agree with a *chosen* tool (`compat.blood:171`).

Issue #14 recorded one game, Stardew Valley, through a change to Proton and back:

| Stage | Chosen tool | Installed depot | `compat.vdf` | Today | Right |
|---|---|---|---|---|---|
| A. Native | none | Linux | none | native | native |
| B. Proton chosen, update waits | `proton-stable` | Linux | none | Proton | Proton (the choice) |
| C. Update done | `proton-stable` | Windows | Windows | Proton | Proton |
| D. Back to default, update done | none | Linux | **Windows, stale** | **Proton** | native |
| E. After the first start | none | Linux | none | native | native |

In stage D no tool is chosen, so nothing contradicts the record. No test of `steam_tests.blood` has a `compat.vdf`.

The former edition has the same fault: `Compat::resolve` in `crates/plugin-steam/src/discovery/compat.rs` at the tag
`legacy-tauri` uses the same order and drops the record only against a chosen tool. There is no solution to take from it.

## Decision

### D1. Clear depots beat the record when no tool is chosen

The record is ignored when all of this is true:

- `CompatToolMapping` has no entry for the game;
- appinfo knows the game;
- of the installed depots that count (not shared, not of a DLC, with a system that the app supports), at least one is there
  and **none** is for the system of the record.

Then the order goes on as if there were no record. In stage D this gives Linux, and the tool is the Linux runtime.

The rule needs *none*, not *some*. A game that runs in Proton can have a Linux depot next to the Windows one, for example of a
server. With depots of both systems the record decides, as today. The rule is the same for a `linux` record next to Windows
depots only.

A game with a chosen tool is not touched. The present rule covers it, and stage B needs the choice to win over the old depot.

*Rejected:* always the depots before the record. `installed_system` answers Linux when both are there, so a Proton game with a
Linux depot would become native.

*Rejected:* the record only with a chosen tool. A Windows game in the default Proton has no chosen tool. Its record is right,
and without known depots it is the only source.

*Rejected:* reading the program files. A native game can start with a script, and the folder can have programs of both
systems. Issue #14 shows such a case.

*Rejected:* the Proton folder (`compatdata`) as a sign. It stays after the return to native.

## Specification

The scenario "Two Steam accounts" says that the override of the last account decides without an exception. The change therefore
modifies the requirement "Steam Linux execution facts", in this scenario only. The account is chosen first and its record is
checked afterwards.

## Risks

- During a download Steam may already list the new depots. The badge then shows the build that Steam is installing. A state
  for "waiting" is another part of issue #14.
- Depots without a system in appinfo prove nothing. Such a game keeps the present behaviour, also in stage D.
- The experiment covers one game. Task 2.2 repeats it.
