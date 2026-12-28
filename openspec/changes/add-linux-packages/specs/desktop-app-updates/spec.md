# Spec Delta

## ADDED Requirements

### Requirement: Update of a copy from a package
A copy from a .deb or a .rpm SHALL download the package of its own kind after the user chose to update, and SHALL ask the system for
the permission of an administrator for each installation. Before the user chooses, the app SHALL say that the system asks for
the password. When no permission comes, the version that runs SHALL stay, and the user SHALL be able to try again without a
second download. On a system without `pkexec` or the package manager, the app SHALL only offer the download page.

#### Scenario: Update with the password
- **WHEN** the user chooses to update and gives the password
- **THEN** the package manager installs the new package, and the app offers a restart

#### Scenario: No password
- **WHEN** the user closes the question for the password
- **THEN** no file of the app changes, the app says why, and Install now asks again

### Requirement: The process of root trusts only GameNode
The process that runs as root SHALL take the public keys, its version and the kind of package from the installed program and not from
its caller. It SHALL copy the package to a folder that only root can open, and SHALL install that copy only when the description has a
signature of the named channel, its version is newer than the installed one, and the size and the SHA-256 of the copy are the
ones of the description. It SHALL remove its folder at the end.

#### Scenario: File changed after the check of the app
- **WHEN** another program changes the package or the description before the process of root reads it
- **THEN** nothing is installed

#### Scenario: Old package
- **WHEN** the description has a good signature and a version that is not newer than the installed one
- **THEN** nothing is installed
