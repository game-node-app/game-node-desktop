# Spec Delta

## Purpose

Keep the save copies of a user in their own Google Drive and let them continue a game on another computer, without a silent loss or replacement of saves.

## ADDED Requirements

### Requirement: Connect a cloud
The user SHALL be able to connect one Google Drive account in the system browser, with or without a GameNode account. The application SHALL ask only for access to files that it makes itself. Settings SHALL show the account, the space in use and a way to disconnect. A build without a Google client SHALL NOT show cloud saves.

#### Scenario: Connect
- **WHEN** the user chooses Connect in the row of Google Drive and agrees in the browser
- **THEN** Settings shows the account, and the copies that exist begin to go to the cloud

#### Scenario: Cancelled sign-in
- **WHEN** the user closes the browser page, refuses, or gives no answer for five minutes
- **THEN** the application stays without a connection, says so and offers to try again

#### Scenario: Answer that was not asked for
- **WHEN** another program sends a sign-in answer with a wrong or missing state
- **THEN** the application ignores it

### Requirement: The provider is a row of the cloud
Settings SHALL have a group for the cloud, in which the provider is a row with its name. Texts SHALL name the provider only where it matters, such as its sign-in or its space, and SHALL say "the cloud" elsewhere.

#### Scenario: Not connected
- **WHEN** the user opens the backup settings without a connected cloud
- **THEN** the group says what the cloud is for, and the row of Google Drive has the button Connect

### Requirement: Cloud sign-in is kept safely
The cloud sign-in SHALL be in the same protected storage as the GameNode session. It SHALL NOT be in the database, in copies of the data, in logs or in the problem report.

#### Scenario: Access removed at Google
- **WHEN** Google refuses the saved sign-in
- **THEN** uploads wait, local copies go on, and the application asks the user to connect again

### Requirement: Disconnect keeps the saves
A disconnect SHALL delete the sign-in from this computer, also without a connection. It SHALL NOT end other sign-ins of the user with GameNode at Google. It SHALL NOT delete local copies or files in the cloud, and the application SHALL say so before it disconnects.

#### Scenario: Disconnect and connect again
- **WHEN** the user disconnects and later connects the same account
- **THEN** the cloud history is there, and equal versions are not sent again

#### Scenario: Account of the website
- **WHEN** a user who signs in to the GameNode website with Google disconnects the cloud
- **THEN** the sign-in of the website and the clouds of their other computers still work

### Requirement: New copies are sent by themselves
With a cloud connected, the application SHALL send each new successful copy of a game whose cloud mode is not Off. A failed upload SHALL NOT change the result of the local copy. Waiting uploads SHALL survive a restart. A copy made while its game was open SHALL NOT be sent.

#### Scenario: No connection
- **WHEN** a copy is made without internet
- **THEN** the copy is successful, the game shows that it waits for the cloud, and the upload starts when the connection returns

#### Scenario: Upload interrupted
- **WHEN** the application ends during an upload
- **THEN** the next start continues or repeats it, and no computer sees an incomplete version

#### Scenario: Drive is full
- **WHEN** Google Drive has no space
- **THEN** the application says so once, keeps the uploads waiting and goes on with local copies

#### Scenario: Automatic copies are off
- **WHEN** automatic copies are off for a game, its saves changed, and another computer sent a newer version
- **THEN** nothing is copied or sent by itself, and the conflict is shown

#### Scenario: Nothing seen of the cloud yet
- **WHEN** the application starts and its first look for versions fails
- **THEN** no copy is sent until a look succeeds, and the time of the last look does not change

### Requirement: First connection covers the library
After the first connection the application SHALL send the newest copy of each game, then look for saves of installed games without a copy. It SHALL list the games with saves above 100 MB and the games without known saves, and SHALL send large ones only when the user chooses them.

#### Scenario: Games that were never played with GameNode
- **WHEN** a user with 30 installed games and 4 copies connects a cloud
- **THEN** the 4 copies are sent, the other 26 games are searched, and those with saves up to 100 MB get a copy that is sent

### Requirement: Cloud mode of a game
Each game SHALL have a cloud mode: Sync, Backup only, or Off. The usual mode SHALL be Sync. For a game whose own store syncs its saves, as the save list says, the usual mode SHALL be Backup only. In Backup only, the application SHALL send copies and SHALL NOT report newer saves of other computers.

#### Scenario: Game with Steam Cloud
- **WHEN** a Steam game that the save list marks with Steam Cloud gets its first copy
- **THEN** its mode is Backup only, and the user can change it to Sync

### Requirement: The same game on two computers
The application SHALL recognise a game by its store and store id, else by its title in the save list when exactly one local game has it. An emulated game SHALL be recognised by its system and the content of its file, and shared saves by their emulator. For other games the user SHALL be able to link a local game to one in the cloud and to undo the link.

#### Scenario: Two stores
- **WHEN** a game comes from Epic on Windows and from Heroic on Linux
- **THEN** both use the same cloud history, because the save list has one title for them

#### Scenario: Two editions on one computer
- **WHEN** two installed games have the same title in the save list
- **THEN** neither is linked by title, and the user chooses

#### Scenario: Other link during an upload
- **WHEN** the user links a game to another history, or undoes the link, while a copy of it is sent
- **THEN** the upload stops, and its end does not change the new choice

#### Scenario: Game that is new on this computer
- **WHEN** the user installs a game that has a cloud history and did not play it here yet
- **THEN** the application finds its save places, and the newest version waits before the first play

### Requirement: The present saves decide
The application SHALL compare the saves on the disk, not the last copy, with the version that this computer last had and with the newest cloud version. Equal content SHALL count as in sync, whatever its age or path. A version SHALL count as newer only when it descends from the version that this computer had, never by its clock.

#### Scenario: Played while GameNode was closed
- **WHEN** the saves changed without a session that GameNode saw, and the cloud did not change
- **THEN** a copy is made and sent, and nothing is offered for restore

#### Scenario: Saves changed by another program
- **WHEN** another program changes the saves while the application is open, and the user looks for new versions
- **THEN** the application reads the saves again, and a copy is made and sent

#### Scenario: Wrong clock
- **WHEN** the clock of another computer is one day ahead
- **THEN** the decision is the same as with a correct clock

#### Scenario: Store already brought the saves
- **WHEN** Steam Cloud already put the same saves on this computer
- **THEN** the game is in sync and no message is shown

### Requirement: Pending restores have a page
A newer cloud version SHALL wait on the page Cloud saves with its computer, time and play time. The page SHALL restore one version or several selected ones, each after one confirmation that names the games. A message on Home and a number in the app menu SHALL lead to the page. The application SHALL NOT replace saves without a confirmation.

#### Scenario: Several games
- **WHEN** three games wait, one of them with a conflict, and the user restores the selected ones
- **THEN** the two games without a conflict are restored one after the other, each result is shown, and the conflict still waits

#### Scenario: Not now
- **WHEN** the user leaves the page without a choice
- **THEN** nothing changes on the disk and the versions still wait

### Requirement: Ask before a game starts
When the user starts a game with a pending restore from GameNode, the application SHALL offer Restore and play, Play with the saves of this computer, and Cancel. It SHALL look for a newer version for at most three seconds, and a missing connection SHALL NOT stop or delay the start longer.

#### Scenario: Restore and play
- **WHEN** the user chooses Restore and play and the restore succeeds
- **THEN** the game starts with the restored saves

#### Scenario: Restore fails
- **WHEN** the restore does not succeed
- **THEN** the game does not start and the reason is shown

#### Scenario: Started from the store
- **WHEN** a game with a pending restore starts outside GameNode
- **THEN** a notification says that newer saves wait, and the game is not stopped

### Requirement: Conflicts lose nothing
When the saves of this computer and of the cloud both changed, or this computer has different saves and never had a cloud version, the application SHALL ask which to use. It SHALL show the computer, time and play time of both. The choice SHALL make one version that follows both, and the other SHALL stay in the history.

#### Scenario: Keep this computer
- **WHEN** the user keeps the saves of this computer
- **THEN** they become the newest version, and other computers get them as a normal pending restore

#### Scenario: Use the cloud
- **WHEN** the user takes the cloud version
- **THEN** the present saves are copied and sent first, and then replaced

#### Scenario: Two computers send at the same time
- **WHEN** two computers send a version that follows the same one
- **THEN** both versions stay, and each computer shows a conflict

#### Scenario: Present saves cannot be sent
- **WHEN** the user takes the cloud version and the present saves do not reach the cloud
- **THEN** nothing is replaced, the reason is shown, and the conflict still waits

#### Scenario: Another version during the answer
- **WHEN** a third computer sends a version after the user kept the saves of this computer and before they are sent
- **THEN** that version is not replaced, and the conflict with it is shown

#### Scenario: New copy during an upload
- **WHEN** a second copy of a game is made while the first one is on its way
- **THEN** the second one follows the first one, and no conflict is shown

### Requirement: Saves fit the other computer
A cloud version SHALL be restored to the places of this computer: its user folder, its game folder and its prefix. Every target SHALL be shown and SHALL pass the rules for safe save places. When one path has no safe place here, the application SHALL refuse the whole restore, write nothing and say why.

#### Scenario: Windows to Steam Deck
- **WHEN** saves of a game on Windows are restored for the same game with Proton
- **THEN** its files are in the user folder and the game folder of the prefix, and the registry files of the prefix are unchanged

#### Scenario: Steam Deck to Windows
- **WHEN** saves from a prefix are restored on Windows
- **THEN** the files are in the folders of the Windows user, and no file of the prefix registry is written

#### Scenario: Other user name and game folder
- **WHEN** the other computer had the user `ana` and the game in another folder
- **THEN** the files go to the present user and the present game folder

#### Scenario: Documents in another place
- **WHEN** Windows keeps the Documents folder of one computer in OneDrive
- **THEN** saves of Documents go to the Documents folder of each computer

#### Scenario: Saves changed after the plan
- **WHEN** the present saves changed after the confirmation showed them
- **THEN** they are not lost: they are sent first, or the restore is refused and the user decides again

#### Scenario: Prefix is not there yet
- **WHEN** the game never started on this Linux computer
- **THEN** the application asks the user to start the game once, and the version still waits

#### Scenario: Native version
- **WHEN** the saves come from a native Linux version and this computer has the Windows version
- **THEN** the application says that the saves are of another system and does not offer the restore

#### Scenario: Emulator on another system
- **WHEN** the saves of an emulated game or of an emulator come from another system, or from a Flatpak or a folder beside the program
- **THEN** they go to the folder that the same emulator uses on this computer

#### Scenario: Two installations of an emulator with saves
- **WHEN** a version also has files of a folder that the emulator did not use on the other computer
- **THEN** these files keep their own folder and never mix with the saves in use, and when that folder has no place on this computer the restore is refused, names the file and changes nothing

#### Scenario: Restore stops in the middle
- **WHEN** a restore wrote some files and then failed
- **THEN** nothing is sent by itself, and the user chooses between the saves here, the version and the local copies

### Requirement: Prefix paths keep existing letter case
For a restore into a prefix, a folder or file that already exists with another letter case SHALL keep its existing name, also in nested folders. Two entries of one folder whose names differ only by letter case SHALL refuse the whole version with `BadName` and write nothing. A name with no existing entry SHALL keep the name of the record. Native Linux paths SHALL stay case-sensitive.

#### Scenario: Existing folder in another letter case
- **WHEN** a Windows version has `.../Game/Saves/new.sav` and the prefix already has `.../Game/saves/old.sav`
- **THEN** the file goes to `.../Game/saves/new.sav`, the existing folder is updated, and no second folder is made

#### Scenario: Two folders or files in another letter case
- **WHEN** one folder of the prefix has two entries whose names differ only by letter case, such as `Saves` and `saves`
- **THEN** the plan and the restore refuse the whole version with `BadName`, name the ambiguous path, write nothing and leave the saves untouched

#### Scenario: New folder in a prefix
- **WHEN** no existing entry matches a folder or file of the version
- **THEN** it is made with the name of the record

#### Scenario: Native Linux case
- **WHEN** the saves of a native Linux version have another letter case than an existing folder
- **THEN** the paths stay case-sensitive and the existing folder is not reused for another name

### Requirement: Registry values that stay behind
When a version has registry values that cannot go to this system, the application SHALL say so before the restore and SHALL restore the files. A version with only registry values SHALL NOT be offered on another system. The registry files of a prefix SHALL never come from the cloud, also not for a version of the same computer.

#### Scenario: Files and registry
- **WHEN** a Windows version with files and registry values is restored to a prefix
- **THEN** the confirmation says that some settings do not come along, and the files are restored

### Requirement: Cloud data is not trusted
The application SHALL check the size and the content of a downloaded version against its record and with the backup program before a restore. A record SHALL NOT choose a program, a rule or a place outside those of the local game. A record of a newer unknown form SHALL be left alone with a hint to update.

#### Scenario: Damaged file
- **WHEN** a downloaded version differs from its record
- **THEN** it is not used, the saves are unchanged, and the application offers to try again

#### Scenario: Path outside the game
- **WHEN** a changed record names a file outside the save places of the local game
- **THEN** the restore is refused

#### Scenario: Entry with a false id
- **WHEN** an entry in the cloud has an id that is not a plain id, such as a path
- **THEN** it does not count as a version, and no file is written for it

#### Scenario: Copy changed while it was sent
- **WHEN** the cloud has other bytes for a copy than its record will name
- **THEN** that file is deleted, no record is written, and the copy is sent again

### Requirement: Cloud history is limited
The cloud SHALL keep as many versions of a game as its local retention says, and always each newest version and each version of an open conflict. The application SHALL delete only files that it made, oldest first, after a successful upload. The user SHALL be able to delete the cloud saves of one game after a confirmation.

#### Scenario: Eleventh version
- **WHEN** the eleventh version is sent and the retention is ten
- **THEN** the oldest version leaves the cloud, and no local copy is deleted

#### Scenario: Deletion that fails
- **WHEN** the cloud saves of a game cannot be deleted, and the user then turns the cloud on again for that game
- **THEN** the application first says that the copies were not deleted, and after the change no later action deletes them without a new confirmation

#### Scenario: File deleted by the user in Drive
- **WHEN** the user deletes a version in Google Drive
- **THEN** it leaves the list, and the application does not stop with an error

### Requirement: Cloud state is visible
The page of a game and its save dialog SHALL show the cloud state: in sync with its time, sending, waiting, newer version, conflict, blocked with a reason, or failed with a way to try again. The save dialog SHALL show the cloud with the name of the provider as a section apart from the copies on this computer, and list cloud versions with their computer there. Texts SHALL be in English and Portuguese.

#### Scenario: After an upload
- **WHEN** a copy reached the cloud
- **THEN** the game shows that it is in the cloud and when

### Requirement: Looking for new versions is light
The application SHALL look for new versions after its start, when its window gets the focus, before a start of a game and every 15 minutes while it runs, and not more often than once a minute except before a start. It SHALL use one list request when nothing changed.

#### Scenario: In the tray
- **WHEN** the application is in the tray for an hour and nothing changes
- **THEN** it sends about four list requests and downloads no save
