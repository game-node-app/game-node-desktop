# Design

## Context

`package_of` writes `<package>.sha256` after every download, with the digest that it calculated
(`packages/engine/toolwork.blood:158-179`). It needs this file to check a package again when the release has no digest.
`cached` takes the presence of the same file as the proof of a verification (`toolwork.blood:132`). The settings show the
text for it (`packages/views/settings_library.blood:369`).

## Decision

### D1. The file says where the digest comes from

The first line stays the digest. A second line `published` is there only when the digest was equal to the one of the release.
`cached` reads the file, and `verified` is true only with this line. `package_of` compares with the first line only.

When a package on the disk is equal to a digest that the release publishes, `package_of` writes the line. So a package of an
earlier version gets the claim back at its next use, without a download.

*Rejected:* no file without a published digest. A damaged package could not be found, and would be downloaded each time.

*Rejected:* taking all present files as verified. It would keep the wrong claim.

## Risks

- An earlier version of the app reads the whole file as the digest. For a release without a digest there is no second line, so
  nothing changes. With a published digest it does not read the file.
- Packages that were really verified show no claim until their next use. A missing claim is better than a wrong one.
