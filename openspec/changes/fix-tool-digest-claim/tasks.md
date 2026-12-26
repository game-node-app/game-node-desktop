# Tasks

## 1. The claim

- [x]  Write a test that fails today: a package from a release without a digest is in the list of the cache with
      `verified` false.
- [x]  Write the second line as in D1, and read it in `cached`. Test 1.1 passes.
- [x]  Test: a release with a digest gives `verified` true; a file with one line gives false, and true after
      `package_of` compared it with a published digest, without a download.
- [x]  Test: a package without a published digest that changed on the disk is downloaded again.

## 2. Checks

- [x]  `scripts/gnb test gn.engine`, `scripts/gnb check gamenode`.
