# desktop-captures Specification

## Purpose

Find the pictures of the screen that belong to a game, show them in its diary and in the recap, and send
to the GameNode profile only those that the user picks.

## Requirements

### Requirement: Find the captures of a game
The app SHALL look for JPEG and PNG pictures in the folder that the manifest of the store names for the
game. On Windows it SHALL also look in the folders of the system for screenshots and game captures, and
SHALL take from there only pictures made during a session of the game. A game SHALL show at most the 200
newest ones in its diary.

#### Scenario: Folder of the store
- **WHEN** the manifest of a store names a capture folder and the game has pictures there
- **THEN** all of them are in the diary of the game

#### Scenario: Folder of Windows
- **WHEN** the user made a screenshot with Windows during a session, and another one the day after
- **THEN** only the first one is in the diary of the game

#### Scenario: Linux
- **WHEN** the store of a game names no capture folder on Linux
- **THEN** the diary shows no captures

### Requirement: Small pictures of large captures
The diary, the recap and the window to send captures SHALL show a small picture of each capture, cut in the
middle to the shape of its place. For a large JPEG file the app SHALL read only as many pixels as the small
picture needs, and at least 1.5 times its size in both directions. A file that cannot be read this way
SHALL be read whole. The covers of games SHALL NOT be read this way.

#### Scenario: Capture in 4K
- **WHEN** the diary shows a JPEG capture of 3840x2160 pixels in a place of 296x166 pixels
- **THEN** the app holds a picture of 480x270 pixels while it makes the small one, and not the whole capture

#### Scenario: Small capture
- **WHEN** a capture of 1280x800 pixels shows in the same place
- **THEN** the app reads the whole file, because the reduced one has too few pixels to look sharp

#### Scenario: Broken file
- **WHEN** a capture is cut off in the middle
- **THEN** its place stays without a picture, and the other captures show

### Requirement: Nothing goes by itself
A capture SHALL leave this computer only after the user picked it and chose to send it. Finding and showing
captures SHALL send nothing. The app SHALL send only pictures that it showed for that game. This SHALL NOT
depend on Sync with GameNode.

#### Scenario: Open the window
- **WHEN** the user opens the window to send captures and closes it
- **THEN** nothing was sent

#### Scenario: One of ten
- **WHEN** the user picks one of ten captures and sends it
- **THEN** only that file goes to GameNode

### Requirement: Text, audience and spoiler
Before sending, the user SHALL be able to add a text of at most 280 characters, to choose who can see the
captures (everyone, followers or only the user) and to mark a spoiler. The choices SHALL apply to all
captures of the request.

#### Scenario: Text too long
- **WHEN** the text has more than 280 characters
- **THEN** the window shows the count, and the captures cannot be sent

#### Scenario: Only me
- **WHEN** the user chooses Only me and sends two captures
- **THEN** both go to GameNode with that audience

### Requirement: Sending needs an account and a match
Captures SHALL be sent only with a verified GameNode session and for a game that is matched. Otherwise the
window SHALL say why and SHALL keep the button off.

#### Scenario: No match
- **WHEN** the game has no GameNode match
- **THEN** the window says so, and nothing can be sent

### Requirement: Progress, stop and result
Captures SHALL go one after the other in the background, with their progress in the window. Stop SHALL let
the present one end and SHALL send no more. The result SHALL tell how many were sent and the first problem.
When the window is closed, a message SHALL tell the result.

#### Scenario: Close the window
- **WHEN** the user closes the window while captures are sent
- **THEN** the sending goes on, and a message tells the end and offers to open the profile

#### Scenario: Stop
- **WHEN** the user stops after the first of three captures
- **THEN** the others are not sent and do not count as failed

### Requirement: Problems with a capture
A file that is gone, is larger than 25 MB or is of a kind that GameNode does not take SHALL fail alone. A
problem that would meet every capture, such as no connection, an ended session, no space or the limit of
the day, SHALL end the request. The app SHALL tell the problem in words.

#### Scenario: File is gone
- **WHEN** the second of three picked files was deleted
- **THEN** the first and the third are sent, and the result says that a file is not there any more

#### Scenario: Limit of the day
- **WHEN** GameNode says that the limit of the day is reached
- **THEN** the rest is not tried, and the result says to try again tomorrow

### Requirement: Remember what was sent
The app SHALL remember for the account which captures are on GameNode, and SHALL mark them in the diary and
in the window. The user SHALL still be able to send one again.

#### Scenario: Mark after a restart
- **WHEN** the user sent a capture and starts the app again
- **THEN** the capture has the mark On GameNode
