# Tasks

## 1. The claim

- [ ] 1.1 Write a test that fails today: a package from a release without a digest is in the list of the cache with
      `verified` false.
- [ ] 1.2 Write the second line as in D1, and read it in `cached`. Test 1.1 passes.
- [ ] 1.3 Test: a release with a digest gives `verified` true; a file with one line gives false, and true after
      `package_of` compared it with a published digest, without a download.
- [ ] 1.4 Test: a package without a published digest that changed on the disk is downloaded again.

## 2. Checks

- [ ] 2.1 `scripts/gnb test gn.engine`, `scripts/gnb check gamenode`.
