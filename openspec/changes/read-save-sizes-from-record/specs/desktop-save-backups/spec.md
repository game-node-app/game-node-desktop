# Spec Delta

## ADDED Requirements

### Requirement: The history asks the backup program only what it needs
The application SHALL read the size of each copy from the record of the backup program when that record gives the same size as a restore plan. It SHALL ask for the restore plan of a copy whose size the record cannot prove. One history request SHALL check the version of the backup program before its first question, and again when the program file changed. Making and restoring copies SHALL keep their own version check, and a restore SHALL keep its complete plan.

#### Scenario: Ten ordinary copies
- **WHEN** the history of a game with ten whole copies is read
- **THEN** the backup program starts once for its version and once for the list, and the sizes are those of the restore plans

#### Scenario: A size that is not certain
- **WHEN** a copy holds only registry keys, or the record has an unknown layout
- **THEN** its size comes from the restore plan of that copy

#### Scenario: The backup program changes in the middle
- **WHEN** the file of the backup program changes between two questions of one history request
- **THEN** its version is checked again before the next question
