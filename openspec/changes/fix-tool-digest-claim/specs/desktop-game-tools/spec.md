## ADDED Requirements

### Requirement: Verified means compared with the release

The application SHALL show a cached tool package as verified only when its SHA-256 digest was equal to the digest that the
release published. A digest that the application calculated itself SHALL only serve to find a package that changed on the disk.

#### Scenario: Release without a digest

- **WHEN** a package is downloaded from a release that publishes no digest
- **THEN** the package can be used, and the list of the cache does not call it verified

#### Scenario: Release with a digest

- **WHEN** a downloaded package has the digest that its release published
- **THEN** the list of the cache calls it verified

#### Scenario: Package of an earlier version

- **WHEN** a cached package has only a digest from an earlier version of the application
- **THEN** it is not called verified until it was compared with a published digest
