# Spec Delta

## ADDED Requirements

### Requirement: Changes of library entries run in order
The application SHALL work on one change of GameNode library entries at a time: adds, edits, status changes, collection changes and undos, in the order the user asked for them. Each change SHALL read an entry after the change before it has ended and before writing it. A change SHALL NOT be dropped because another one is running.

#### Scenario: Status and collection of the same game
- **WHEN** the user changes a game from Playing to Finished and adds it to a collection before the first change ends
- **THEN** the game ends as Finished and in that collection, with its other collections kept

#### Scenario: Two status changes
- **WHEN** the user sets Finished and then Dropped before the first change ends
- **THEN** the game ends as Dropped, with one write or two

#### Scenario: The change before fails
- **WHEN** GameNode refuses a change while one for another game waits
- **THEN** the failure is reported and the waiting change still runs

#### Scenario: The dialog of a single add closes
- **WHEN** the user closes the dialog after the write was sent, with another change waiting
- **THEN** the write is read back and reported, and only then the waiting change starts

#### Scenario: Sign-out with waiting changes
- **WHEN** the account signs out while changes wait
- **THEN** no further request is sent for them, and they stay for the next sign-in of that account

### Requirement: The status chosen in a recap is not lost
A status saved in the recap of a session SHALL be taken as a change of the library entry, also while another change runs and also when only this entry, not the whole account library, was read. The recap SHALL stay open with the choices while the membership of the game is not known. A change that later fails SHALL be reported.

#### Scenario: Another status change is running
- **WHEN** the user saves Finished in the recap while a batch status change is running
- **THEN** the recap closes and the game becomes Finished after the batch

#### Scenario: The account library was not read completely
- **WHEN** the complete read failed, the entry of the game was read, and the user saves a status in the recap
- **THEN** the status is written to GameNode

#### Scenario: Membership being checked
- **WHEN** a save reaches the application while the membership of the game is being checked
- **THEN** nothing is sent and the recap stays open with the choices
