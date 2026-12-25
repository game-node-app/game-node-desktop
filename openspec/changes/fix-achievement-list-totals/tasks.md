# Tasks

## 1. Tests that fail today

- [x] 1.1 `packages/engine/engine_tests.blood`: read the achievements of a game with one unlocked, close the
  dialog, delete the rows of `achievements`, and open it again. Today the test program ends at the subtraction
- [x] 1.2 The same with the table `achievements` removed, so that the read fails

## 2. Engine

- [x] 2.1 Give the list of `AchievementList` in `jobs.blood` as an `Option`, and let `keeper.blood` answer `.None`
  after a failed read
- [x] 2.2 Replace `Ach.list` by the enum with `Waiting`, `Here` and `Unreadable`, and change `ach_open`,
  `ach_read`, `ach_answer` and `.CloseAchievements`
- [x] 2.3 Add `unreadable` to `AchievementListView` and set it
- [x] 2.4 Take the counts from the list, or from the summary while there is no list; 1.1 and 1.2 pass with
  `unreadable` and the counts of the summary
- [x] 2.5 Test: a saved list that is shorter than the unlocked count of the summary shows its own counts
- [x] 2.6 Test: after `Unreadable`, new pictures and a failed answer of the store send no second read, and
  closing and opening sends one
- [x] 2.7 Test: a complete answer of the store replaces `Unreadable` by the list, and an answer without
  achievements empties an open list
- [x] 2.8 Keep the unlocks of the diary when a read fails. Test it with an open diary

## 3. Dialog

- [x] 3.1 Add the new text to `packages/i18n/texts.json` in English and Portuguese, and run `scripts/gnb texts`
- [x] 3.2 Change `ach_note` to the order in D4. Test in `packages/views/screen_tests.blood`: loading,
  unreadable, no achievements (`None`, and `Ready` with an empty list), failed, and a filter without rows

## 4. Checks

- [x] 4.1 `scripts/gnb test gn.engine`
- [x] 4.2 `scripts/gnb test gn.views`
- [x] 4.3 `scripts/gnb texts --check`
- [x] 4.4 `scripts/gnb check gamenode`
