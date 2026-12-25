# Spec Delta

## ADDED Requirements

### Requirement: Install from WSL uses a Windows folder
`scripts/gnb install --dir` SHALL accept a Windows path or a `/mnt/<drive>/` path and SHALL give the
setup program the Windows form. It SHALL refuse any other folder before it builds. When the setup
program fails, the task SHALL say how to see the reason.

#### Scenario: A folder in the form of WSL
- **WHEN** a contributor runs `scripts/gnb install --dir /mnt/d/Games/GameNode`
- **THEN** the setup program installs in `D:\Games\GameNode`

#### Scenario: A folder of Linux
- **WHEN** the folder is `/home/someone/GameNode`
- **THEN** the task stops before the build and says that the folder must be on a Windows drive

#### Scenario: The setup fails
- **WHEN** the quiet setup program ends with an error
- **THEN** the task gives the exit code and names the program to start without `--quiet`

### Requirement: A package view has one user at a time
Every task that prepares a package view SHALL hold the lock of that view from its first change to the
end of its last program. A task that needs several views SHALL take the locks in one fixed order. A task
that must wait SHALL say for which view.

#### Scenario: A batch and a single check
- **WHEN** `scripts/gnb test-all` runs and a contributor starts `scripts/gnb check gn.views`
- **THEN** the check says that it waits, starts after the batch, and both use whole views

#### Scenario: Two batches
- **WHEN** `scripts/gnb stage` and `scripts/gnb plugin-test` start at the same time
- **THEN** one of them waits and both end

#### Scenario: A task is stopped
- **WHEN** a task is stopped while it holds locks
- **THEN** the next task gets the locks without a repair

### Requirement: Clean-up leaves views in use
`scripts/gnb gc` SHALL NOT remove a view, or the folder of a former worktree, while one of its locks is
held. It SHALL leave it out without waiting, count it in its summary, and SHALL NOT delete the lock file
of a view.

#### Scenario: A former package is still in use
- **WHEN** `gc` runs while another task uses the view of a package that is not in the repository any more
- **THEN** the view stays, and the summary says that one view was in use
