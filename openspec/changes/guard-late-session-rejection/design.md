# Design

## Context

`AuthEvent.Rejected` has no data (`packages/account/auth.blood:36-37`). `Auth.event` acts on it whenever the state is
`SignedIn`: it drops the credential and asks for its deletion (`auth.blood:220-225`). The other events of this
machine carry an operation number, and the header of the file promises that a late answer changes nothing.

Workers send it from:

- `rejected` in `packages/engine/work.blood:11`, used for the library requests (`:214`), ratings (`:64`, `:69`) and
  captures (`:74`), and in `packages/engine/pluginwork.blood:254` for a search by a plugin.
- `packages/engine/localwork.blood:145` and `:154`, for DRM-free games.

Two places in the core call it directly: `play.blood:626` and `measured.blood:219`. Both check `c.play.gen` first
(`play.blood:612`, `measured.blood:229`, `:256`). A sign-out always opens the library of the guest, which changes that
number, so these two are **not** affected today.

A sign-out ends the session at the server too (`packages/engine/keeper.blood`, `SignOut`), so a refusal of requests that
are still open is likely, not rare.

## Goals / Non-Goals

**Goals:** only a refusal of the present session ends it.

**Non-Goals:** ignoring other late answers. Library events, ratings and matches have their own numbers.

## Decisions

### D1. The number travels in `Api`

`Auth` gets `serial: u64`. It grows by one when `checked` reaches `SignedIn`. `Auth.session()` gives it while signed
in, and 0 otherwise. `gn.account.Api` gets `session_no: u64 = 0` (`Api.session()` is already the call that checks a
session, so the field has another name), and `api_of` (`packages/engine/core.blood:116`) fills
it next to the token. So every job that can be refused has the right number without a new field in each job. The
number is never sent to the server.

`AuthEvent.Rejected(u64)` carries it. `rejected` takes the `Api` of the job and sends its `session_no`. `Auth.event` ignores a number that is not the
present one. Because a session number is at least 1, a request without a token (0) can never end a session.

The two direct calls in the core pass `c.auth.session()`; `gen` already tells that the answer is new.

Rejected:

- **Comparing the token.** It would put a secret in a message of the core.
- **Dropping every answer of an old session in the core.** It needs a number in all messages, and most have one.
- **Using `Auth.op`.** It also changes for other reasons.

### D2. The log keeps the difference

`journal` writes "GameNode refused the session" only for the present number, and an information line for a late one.
A log that shows a refusal without a sign-out would mislead.

## Risks / Trade-offs

- The same credential verified twice has two numbers. A true refusal from before the second check is then
  ignored. The next request finds it.
