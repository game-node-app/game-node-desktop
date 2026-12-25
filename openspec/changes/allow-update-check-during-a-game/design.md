# Design

## The type comes from Steam

The plugin reads `common.type` in the app info cache, as it does on Linux. An `application` gets the field
`executable` with an empty text. For the engine that means "the program is not known, so nothing counts", so
the engine needs no rule about Steam. A list of ids would need care for each new program.

When the cache cannot be read, the last answer stays. An item without a type stays a game.

## The message

`UpdateView.game` has the name of the game that began first. Without a name the message says "A game".
The engine sets it only together with the trouble `GameRunning`.

## Risk

A game to which Steam gives the type `Application` is not marked as running on Windows. Its time still comes from Steam.
