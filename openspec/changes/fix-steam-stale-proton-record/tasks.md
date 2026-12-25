# Tasks

## 1. The stale record

- [ ] 1.1 In `packages/plugin_steam/steam_tests.blood`, add a test with the stages A to E of the design: an app with a Windows
  and a Linux depot, `config.vdf`, `compat.vdf` of one account, and the app manifest of each stage. Stage D fails today.
- [ ] 1.2 In stage D, also expect that `execution_tool` names the Linux runtime although the Proton folder of the game is
  still there.
- [ ] 1.3 Add the cases in which the record must win: depots of both systems, only shared depots or depots of a DLC, depots
  without a system, and a game that appinfo does not know.
- [ ] 1.4 Add the opposite case: a `linux` record and only the Windows depot gives Proton.
- [ ] 1.5 Add two accounts with different records, and only the Linux depot installed: the game is native.
- [ ] 1.6 Drop the stale record in `Compat.fields` as in D1.

## 2. Documents and checks

- [ ] 2.1 Correct *Sources and precedence* in `docs/steam-linux-execution.md`: when the record of `compat.vdf` does not count,
  and that Steam removes it at the next start of the game.
- [ ] 2.2 On Linux, repeat the steps of issue #14 with a game that has both builds: native, Proton, back to default without a
  start, first start. Scan at each step and compare the badge with Steam. Record it in `docs/linux-verification.md`.
- [ ] 2.3 Run `scripts/gnb test gn.steam`, `scripts/gnb plugin-test` and `scripts/gnb check gamenode`.
