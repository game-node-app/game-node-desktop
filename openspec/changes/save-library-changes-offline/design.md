# Design

## Context

[docs/offline.md](../../../docs/offline.md) describes the rules and the files. This page has the decisions behind them.

## Decisions

### D1. A wish per game, not a queue of requests

The database keeps what the user wants for a game (`Change`, `packages/library/outbox.blood`). GameNode takes whole entries,
so a saved request would later overwrite what changed on the website. The wish is put on the entry that is read right
before the write. Sending it twice gives the same entry, which makes a lost answer harmless.

Rejected: a list of requests to replay. It needs an id that the server knows for each request, and the server has none.

### D2. The later wish wins for a field

The server has no version of an entry, so a conflict in one field cannot be seen. The change that is sent last wins.
Collections are kept as additions and removals, so changes on both sides stay.

### D3. The connection comes from requests

The network state of the system does not tell whether GameNode answers. A request without an answer is a doubt, and one
check of the session settles it. The waits grow from 5 seconds to about 5 minutes and differ a little per computer.

Rejected: a regular ping. It costs work in the tray and tells nothing while all is well.

### D4. Status codes

408, 425, 429 and 5xx, and an answer that cannot be read, count as no answer. Other failures are refusals. A refused session keeps the
changes for the next sign-in of the account.

### D5. No collection without its id

The server makes the id of a collection. A made-up id would have to be replaced in every waiting change, so creating a
collection stays online.

## Risks / Trade-offs

- A change that waits for days can overwrite a newer change of the same field on the website (D2).
- A refusal can come long after the user made the change. The message then comes late, but it comes.
