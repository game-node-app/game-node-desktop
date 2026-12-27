# Spec Delta

## ADDED Requirements

### Requirement: A store can name folders with compatibility tools
The manifest of a store plugin that comes with the application SHALL be able to name folders with Linux compatibility tools, relative to its roots or absolute, and to say whether versions may be installed there. The application SHALL refuse this field in a plugin of others. It SHALL know no such folder of a store by itself.

#### Scenario: Steam folders
- **WHEN** Steam is found on Linux and has GE-Proton11-20 in `compatibilitytools.d`
- **THEN** that version can be chosen for a DRM-free game

#### Scenario: Plugin of others
- **WHEN** a package of another publisher has this field
- **THEN** it is refused as an invalid manifest

#### Scenario: Store is not installed or is disabled
- **WHEN** the root of the store is not there, or its plugin is disabled
- **THEN** its folders are not searched, and a version chosen before still works while its folder exists
