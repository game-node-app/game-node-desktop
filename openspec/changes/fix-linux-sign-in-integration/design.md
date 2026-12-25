# Design

## Context

**Place.** `claim_scheme` writes to `$home/.local/share/applications` (`packages/os/setup.blood:41-43`). `xdg-mime` and
`packaging/linux/install.sh` use `XDG_DATA_HOME`, and so does the data folder of the app
(`packages/os/paths.blood:116-119`). `packaging/linux/uninstall.sh:13` has the same fixed place.

**Errors.** `claim_scheme` drops the errors of the file and of `xdg-mime` (`setup.blood:43-44`), and answers only with the
former handler. `.SchemeClaimed` therefore cannot tell the user anything (`packages/engine/core.blood:180`). The browser opens
in any case (`core.blood:317`).

**Two copies.** Each copy writes `gamenode-blood.desktop` (`setup.blood:8`). When the former handler has this name, it counts as
our own and nothing is given back (`setup.blood:45`), although its `Exec` can name another copy. Two copies with their own data
folders can run at the same time, and then the last one that started a sign-in gets the callbacks of both.

**Keyring.** `secret_set` always uses `/org/freedesktop/secrets/aliases/default`
(`packages/os/shim/linux/desktop.c:157-185`). A fresh `gnome-keyring` on its own bus showed what happens without a default
collection: `ReadAlias("default")` gives `/`, `Unlock` of the alias says that all is well, `SearchItems` finds nothing, and
`CreateItem` fails with `UnknownMethod`. The result is `GNOS_ERR_FAILED`. `Desk.secret_set` uses the private file only for
`Unsupported` (`packages/os/desk.blood:207-211`), so the app shows `PersistFailed` and the sign-in is gone at the next start.
The sign-ins of stores take the same way.

**Frames.** `decide` lets an unknown host pass when `webkit_navigation_action_get_frame_name` gives a name
(`packages/login/shim/linux/login.c:50-51`). WebKitGTK gives this name only for a link with a target. In all other cases it is
NULL, also for a frame inside the page. Such frames are refused. This comes from the documentation of WebKitGTK and from
the code; it was not run. On Windows, `NavigationStarting` is only for the page of the window, so frames load there.

## Decisions

### D1. Two general functions in `gn.os`

- `scheme_handler(scheme)` asks `xdg-mime query default` and has three answers: a name, nobody, or *cannot be asked*.
- `register_handler(dir, file, name, exec, scheme)` writes the entry whole or not at all, sets the default, and asks again.
  It answers with nothing or with a `HandlerTrouble`: `NoTool` (no `xdg-mime`), `NotWritten` (the entry cannot be written) or
  `NotSet` (another program is still the handler).

`claim_scheme` uses both. The applications folder comes from `main.blood`: an absolute `XDG_DATA_HOME`, or
`~/.local/share`, as in `paths.blood`. On Windows a failed write to the registry is `NotSet`. A folder that is not absolute is `NotWritten`
and nothing is written, so that an empty setting never puts the entry in the present folder of the process.

### D2. The waiting window shows the reason

`.SchemeClaimed` gets the trouble next to the former handler. The core keeps it until the attempt ends and puts it in the
snapshot; the waiting window shows it as a warning with one step for each case, in English and Portuguese. The log gets the
code, not the paths.

The sign-in goes on. The check can be wrong on a desktop with its own list of programs, and the callback can still arrive.

*Rejected:* stopping the sign-in. It would lock out users for whom it works today.

*Rejected:* a value of `Notice`. It is shown after an attempt, and `.StartSignIn` clears it.

### D3. One entry for each copy

The file is `gamenode-blood-<id>.desktop`; the id is the first eight hex digits of the SHA-256 of the program's path. The
present code then does the rest: the entry of another copy is an ordinary former handler, is kept in the database, and gets
the address back after the sign-in.

Two rules for the former handler:

- an entry of this app whose `Exec` names **this** program is our own: the old `gamenode-blood.desktop` is deleted and nothing is
  given back;
- an entry of this app whose program does not exist any more, as after moving the folder of the `.tar.gz`, is deleted and
  nothing is given back.

`uninstall.sh` looks at `gamenode-blood.desktop` and `gamenode-blood-*.desktop` in the folder of `XDG_DATA_HOME`, in
`~/.local/share/applications` and next to the menu entry. As today, it deletes only an entry whose `Exec` names the copy that is
removed.

*Rejected:* a question to the user before the address is taken. The app takes it only for the sign-in that the user just
started, and gives it back.

*Not solved:* two copies that sign in at the same moment. A scheme has one handler, so the last copy gets the callback and the
other one refuses or never sees it. The user can start that sign-in again.

### D4. The keyring makes its default collection

Before `CreateItem`, `secret_set` asks `ReadAlias("default")`. For `/` it calls `CreateCollection` with a label and the alias
`default`, runs the prompt, and asks for the alias again. The keyring shows its own window, in which the user chooses a
password. When the user closes it, the answer is `DENIED`, and the app says that the sign-in could not be saved, as today.

*Rejected:* the private file. The specification allows it only without a Secret Service, and forbids a silent change to a
store without protection.

*Rejected:* the first collection that exists. In the check above that was `session`, which only lives in memory.

Reading does not change: `SearchItems` looks in all collections. A start or a scan never opens the prompt.

### D5. The answer of the page decides, not its start

At the start of a navigation, WebKitGTK 4.1 does not tell a frame from the page of the window. At the response it does:
`webkit_response_policy_decision_is_main_frame_main_resource` (since 2.40; the present code already needs 2.40). So:

- start, allowed host or `about:blank`: goes on, as today;
- start, another `https` host: goes on, and the app remembers whether the user clicked;
- start, any other address: is refused, as today;
- response for the page of the window from another host: is refused, and the address opens in the browser if the user
  clicked;
- response for a frame: goes on.

The decision is a function without WebKit types, so that a test can call it. It is `gnlogin_decide` in the Linux shim, and uses GLib to read the address. At the start, a
refused address (not `https`, or with a user name) does not open in the browser, also after a click. The answer for a frame
that is not `https` is refused too. New windows do not change. The app takes cookies
and values only at `origin` of the manifest, and that does not change either.

*Rejected:* an extension in the web process, which knows the frame at the start. It is one more library to build and ship for
one question.

*Rejected:* more hosts in each manifest. The hosts of a captcha change, and an entry there would also let the whole window go to
that host.

The price: the first request of a refused page reaches its host, from the temporary profile. Its content is never shown.

## Together with `add-linux-epic-store-plugin`

That change (branch `feat/linux-epic-appimage`) needs the same two operations: its D3 asks `xdg-mime` before a store address
is opened, and its D8 writes an entry for the launcher's AppImage and registers it. Its D8 already asks for reported errors
and for `XDG_DATA_HOME`. Both fit in this way:

- **The functions of D1 are shared.** The change that is implemented first makes them in `packages/os/setup.blood`; the other
  one calls them. There must not be a second `xdg-mime` call in the code.
- **The three answers of `scheme_handler` serve both.** For a store address, *cannot be asked* means that the address is opened
  as before. For the sign-in it is the trouble `NoTool`.
- **What is around them stays apart.** The sign-in takes the address for a moment and gives it back. The launcher keeps it, and
  only after the user agreed. The Epic change therefore uses `register_handler`, not `claim_scheme`.
- **The files do not meet.** Epic has `gamenode-<provider>.desktop`, this change `gamenode-blood-<id>.desktop`.
  `uninstall.sh` also compares `Exec`, so it never deletes an entry that starts an AppImage.
- When this change is first, tasks 5.2 and 7.4 of the Epic change use these functions instead of new ones. When Epic is
  first, task 1.3 here changes its functions only where a case is missing.

## Risks

- `xdg-mime query` can answer late or in another way on some desktops, and the warning would be wrong. The warning does not stop
  anything, and says that the browser *may* not come back.
- An older copy of the app still writes `gamenode-blood.desktop`. It gets the address back like every other copy.
- KDE's Secret Service was not tried. Task 3.3 does it.
- Without the prompt being answered, saving waits up to two minutes. It runs in a worker, and the app stays usable.

## Found and left out

A program path with `"`, `$`, `` ` ``, `\` or `%` makes a wrong `Exec` line (`setup.blood:42`). `install.sh` refuses such
folders; only a copy that runs from its own folder can have one. Task 1.3 writes the line in one place, where it can be
corrected later.
