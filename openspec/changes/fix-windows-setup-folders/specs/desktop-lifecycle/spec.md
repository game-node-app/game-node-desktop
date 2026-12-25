# Spec Delta

## ADDED Requirements

### Requirement: Uninstall works from any drive and can be repeated
The Windows uninstaller SHALL leave the application folder before it removes a file, also when the
folder for temporary files is on another drive. It SHALL remove the entry in the installed apps, the
shortcuts and the start with Windows only after the files are gone. After a failure the entry SHALL stay
and start the uninstaller again.

#### Scenario: The app is on another drive
- **WHEN** the application is in `D:\Games\GameNode`, the temporary folder is on `C:` and the user
  uninstalls it
- **THEN** the application files, the shortcuts and the entry are removed, and no file of the uninstaller
  stays beside the folder

#### Scenario: A file is in use
- **WHEN** a file of the application cannot be removed
- **THEN** the uninstaller shows the error, the entry stays, and a second uninstall works after the file
  is free

#### Scenario: The uninstaller cannot leave
- **WHEN** the uninstaller cannot be moved out of the application folder
- **THEN** it stops with an error and has removed nothing

### Requirement: The setup folder has one form
The Windows setup program SHALL bring the folder of `--dir` into one form before it uses it: with `\`,
without repeated separators and without one at the end. It SHALL refuse a relative path, the root of a
drive or share, `.` and `..` parts, and characters that Windows does not allow, and SHALL change nothing
then.

#### Scenario: A separator at the end
- **WHEN** the setup runs with `--dir D:\Games\GameNode\` while the application of that folder is open
- **THEN** the application is closed, updated in `D:\Games\GameNode`, and its entry names that folder

#### Scenario: An entry of an earlier version
- **WHEN** the entry in the installed apps has the same folder with a `\` at the end and the user
  uninstalls the application
- **THEN** the entry is removed

#### Scenario: A folder that cannot be used
- **WHEN** the setup runs with `--dir GameNode`
- **THEN** it says which form a folder must have, ends with an error code, and writes nothing
