# Design

## Context

### Tray

- `packages/os/shim/windows/desktop.c:669`: the tray thread tries to add the icon once and sends `tray on` or `tray off`.
- Lines 604-607: after the message `TaskbarCreated` it calls `NIM_ADD` and sends nothing.
- `packages/engine/core.blood:469` sets `info.background_supported` from these two events. The interface uses it when the window closes (`views/app.blood:421`) and for the start options (`views/settings.blood:374`).
- `packages/engine/serve.blood:69` also resets the menu texts at `tray on`, so a new icon gets its menu.

### Sign-in address

- `packages/os/setup.blood:33`, `claim_scheme`: reads the command in `HKCU`, writes ours, and returns the former one. It returns "" both when there was none and when it was already ours.
- Line 50, `release_scheme("")` returns at once. So our key stays. `HKCU` wins over `HKLM`, which hides a program that is registered for all users.
- `packages/engine/core.blood:180`: `.SchemeClaimed(before)` replaces the known former program, also with "". When a sign-in starts again before the first one ended, the second claim finds our own command and the name is lost for this run. The database still has it, so the next start gives it back.
- `packages/engine/core.blood:251`: the address is given back only when the former program is not "".

## Goals / Non-Goals

**Goals:** the engine knows if there is an icon; outside a sign-in the computer is as it was before.

**Non-Goals:** become the permanent handler, or repair entries of other programs.

## Decisions

### D1. The icon is added or changed, and the result is sent

At `TaskbarCreated` the shim tries `NIM_ADD`, and then `NIM_MODIFY` if this fails. Windows also sends the message when only the display changed and the icon is still there; `NIM_ADD` fails then. If one of them works, it sends `tray on`, else `tray off`.

*Alternative considered:* try again with a timer after a failed start. Windows already says when the taskbar is ready.

### D2. The app does not show or hide the window because of this

`tray on` changes only what the engine says. A window that the user sees because there was no tray stays open. The present rule for `tray off` stays: a hidden window without an icon is shown.

### D3. A pure function decides what to give back

`scheme_return(now, ours, before) -> Nothing | Restore(str) | Remove`:

| `HKCU` command now | former program | result |
| --- | --- | --- |
| not ours, or none | any | Nothing |
| ours | known | Restore |
| ours | none | Remove |

`Remove` deletes the key of the address in `HKCU`, as the uninstaller does. An entry in `HKLM` is visible again by itself, so there is no need to read it.

The function is tested on Linux; the registry calls are only on Windows.

*Alternative considered:* copy the command of `HKLM` into `HKCU`. The copy would be wrong after that program is moved or removed.

### D4. The engine always gives back after a sign-in

`ReleaseScheme` carries our program path, the home folder is not necessary, and the former program may be "". The engine keeps a flag "the address may be ours". A claim sets it. It is also set at each start, so an entry that an earlier version or a crash left is removed. `flow` gives back when the flag is set and no sign-in is pending. D3 makes this safe to repeat.

On Linux an empty former program stays "nothing to do", as today.

*Alternative considered:* a new column "the address is ours". The registry says this itself, and more reliably.

### D5. An empty answer does not replace a known name

`.SchemeClaimed("")` keeps the former program that the engine knows. The database is written only when the name changes.

## Risks / Trade-offs

- **An address that comes when no sign-in runs does not start GameNode any more.** Such an address was always refused, because the address of a sign-in is valid only for the attempt that is pending. `desktop-lifecycle` agrees: the application registers itself when a sign-in starts, and the scenario of a stopped application is about one that ended while its sign-in was pending.
- **The browser can be slower than the app.** The address is given back only when the sign-in is not pending any more, thus after success, cancel or failure.
- **Two copies of the app in different folders.** Each one compares with its own path and does not remove the entry of the other.
- **`fix-linux-sign-in-integration` changes `claim_scheme` and its answer too.** Apply one after the other. Its message for a failed claim and the flag of D4 fit together: a claim that failed sets the flag too, and D3 then finds nothing to give back.
