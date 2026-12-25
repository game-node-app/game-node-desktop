# Tasks

## 1. Saved changes

- [x] 1.1 `packages/store`: migration 11 with the tables of waiting changes, and a round trip test
- [x] 1.2 `packages/library/outbox.blood`: the wish per game, the join with the present entry, the waits between tries
- [x] 1.3 `packages/engine/rating.blood`: ratings that wait, also after a restart
- [x] 1.4 `packages/account/api.blood`: tell a missing answer from a refusal

## 2. The connection

- [x] 2.1 `packages/engine/connection.blood`: doubt, check, growing waits, Try now
- [x] 2.2 The last account shows as signed in while its session cannot be checked

## 3. The screens

- [x] 3.1 The notice with the number of waiting changes, the account page, the details, the recap and the add dialog
- [x] 3.2 Texts in English and Portuguese, and the offline scenario of `gn.mock`

## 4. Checks

- [x] 4.1 Tests of all packages, and an offline part in `gn.pluginlab`
- [x] 4.2 `gn.pluginlab` and the program with a local server on Linux (WSL) and natively on Windows
- [ ] 4.3 The new screens on Windows
- [ ] 4.4 A real account and a real loss of the network
