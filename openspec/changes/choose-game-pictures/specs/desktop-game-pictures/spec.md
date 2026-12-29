# Spec Delta

## Purpose

Let the user choose which cover and which artwork represent a game in GameNode Desktop, from the pictures of IGDB or from a file, on this computer only.

## ADDED Requirements

### Requirement: Open the pictures of a game
The application SHALL offer "Change pictures…" for one game in the detail pane, in its menus and, for a DRM-free game, in Game settings. It SHALL open a window with the parts Cover and Artwork. An account SHALL NOT be necessary.

#### Scenario: From the detail pane
- **WHEN** the user presses the picture button over the artwork of the detail pane
- **THEN** the window opens with the title and the store of that game, at the part Cover

#### Scenario: Several games selected
- **WHEN** more than one game is selected and the user opens their menu
- **THEN** the menu does not offer "Change pictures…"

#### Scenario: Nobody is signed in
- **WHEN** a guest opens the window for a matched game
- **THEN** the same pictures are offered as with an account

### Requirement: Offered covers
For a matched game, the part Cover SHALL list the default cover first and then every cover option that GameNode lists for the game. Each option SHALL show its label, or the name of its kind when it has none.

#### Scenario: Option with a label
- **WHEN** an option is the cover of the edition "Complete Edition"
- **THEN** it shows its picture with "Complete Edition" below it

#### Scenario: Option without a label
- **WHEN** an option of the kind alternative has no label
- **THEN** it shows "Alternative" in the language of the user

#### Scenario: No other covers
- **WHEN** GameNode lists no option for the game
- **THEN** the window shows the default cover, says that there are no others, and still offers a picture from the computer

### Requirement: Offered artworks
For a matched game, the part Artwork SHALL list the default artwork first and then the other artworks of the game that are wider than high and at least 800 pixels wide. Those without transparency SHALL come first, and within each group the larger ones first.

#### Scenario: Pictures with transparency
- **WHEN** a game has an artwork with transparency and a smaller one without
- **THEN** both are offered, and the one without transparency comes first

#### Scenario: Pictures that do not fit
- **WHEN** a game has an artwork of 256 by 256 pixels and one that is higher than wide
- **THEN** neither is offered

#### Scenario: No artwork
- **WHEN** a game has no artwork
- **THEN** the default says that the cover shows in its place, and a picture from the computer is still offered

### Requirement: A choice applies at once
Choosing a picture SHALL apply it without a further confirmation and SHALL mark it as selected. While it is fetched, the picture before SHALL stay in use. The window SHALL stay open.

#### Scenario: Choose a cover
- **WHEN** the user chooses a cover option
- **THEN** the grid, the list, the detail pane, Home and the dialogs show it, and the option is marked

#### Scenario: Choose an artwork
- **WHEN** the user chooses an artwork
- **THEN** the detail pane, Home and the picture of a session show it

#### Scenario: Two choices in a row
- **WHEN** the user chooses a second picture of the same part while the first is still fetched
- **THEN** the second one is used, whichever arrives first

#### Scenario: The picture cannot be fetched
- **WHEN** the chosen picture cannot be fetched
- **THEN** the window says so, and the picture before stays in use and marked

### Requirement: Return to the default
Choosing the default SHALL remove the choice for that part only. The game SHALL then show what it would show without a choice.

#### Scenario: Default cover
- **WHEN** a game has a chosen cover and a chosen artwork, and the user chooses the default cover
- **THEN** the GameNode cover shows again, and the chosen artwork stays

#### Scenario: Default without a match
- **WHEN** a game without a match has an own cover and the user chooses the default
- **THEN** the placeholder with the title shows

### Requirement: A picture from the computer
Each part SHALL let the user choose a PNG, JPEG or WebP file of at most 20 MB. The application SHALL keep its own copy. A larger or unreadable file SHALL be refused with a localized message, and the picture in use SHALL stay.

#### Scenario: The original goes away
- **WHEN** the user chooses a file and later deletes it
- **THEN** the game still shows the picture, also after a restart

#### Scenario: Another shape
- **WHEN** the file does not have the shape of its place
- **THEN** its middle is shown, cut to that shape and not distorted

#### Scenario: Unreadable file
- **WHEN** the file is not a readable picture
- **THEN** the window says which files work, and nothing changes

#### Scenario: Cancelled file choice
- **WHEN** the user closes the file dialog without a file
- **THEN** nothing changes and no error shows

#### Scenario: Compare with another picture
- **WHEN** the user has an own picture and chooses an option of IGDB in the open window
- **THEN** the own picture stays in the list until the window closes

### Requirement: Which picture a game shows
The choice for a matched game SHALL apply to every entry with that match. The choice for an entry without a match SHALL belong to that entry and SHALL stay when it gets a match, until the user chooses again.

#### Scenario: Two stores
- **WHEN** the same game is in two stores and the user chooses a cover for one entry
- **THEN** both entries show it, also an entry that a later scan adds

#### Scenario: A match comes later
- **WHEN** an entry without a match has an own cover and is then matched
- **THEN** the own cover still shows

#### Scenario: Another match
- **WHEN** the user changes the match of an entry whose cover was chosen for the game before
- **THEN** the entry shows the cover of the new game, and the choice returns with the former match

### Requirement: Choices stay on this computer
Choices and own pictures SHALL be kept on this computer for all its accounts, across restarts. The application SHALL NOT send them to GameNode, and SHALL NOT read or change the cover that the user chose on the website.

#### Scenario: Choice on the website
- **WHEN** the user chose another cover for the game on the website
- **THEN** the desktop app shows its own choice, or the default cover when it has none

#### Scenario: Choice in the desktop app
- **WHEN** the user chooses a cover in the desktop app, with sync on
- **THEN** GameNode gets no request to change a cover

#### Scenario: Restart without a connection
- **WHEN** the app starts without a connection after a choice
- **THEN** the chosen pictures show

#### Scenario: A file is missing
- **WHEN** the file of a chosen picture is missing at the start
- **THEN** the default shows, the choice is kept, and a picture of IGDB is fetched again when there is a connection

### Requirement: Games without a match
For a game without a match, the window SHALL offer the default and a picture from the computer, and SHALL explain that a match brings more pictures, with a way to the match dialog.

#### Scenario: Open without a match
- **WHEN** the user opens the window for a game without a match
- **THEN** no request for pictures is sent, and the window offers "Match…"

### Requirement: Problems while pictures load
The window SHALL open at once and SHALL load its options in the background. When they cannot be read, it SHALL say so and offer to try again, and the default and a picture from the computer SHALL stay available.

#### Scenario: No connection
- **WHEN** GameNode cannot be reached
- **THEN** the window tells it and offers "Try again", and the user can still choose a file

#### Scenario: One small picture fails
- **WHEN** the small picture of one option cannot be fetched
- **THEN** a placeholder shows in its place and the other options stay usable

#### Scenario: Close while loading
- **WHEN** the user closes the window while options load, and opens it for another game
- **THEN** late answers for the first game do not appear in it

### Requirement: No pictures are left behind
Small pictures of the options SHALL be kept only for the open window. A chosen or own picture that no game uses any more SHALL be deleted.

#### Scenario: Close the window
- **WHEN** the user closes the window
- **THEN** the small pictures are deleted from the disk and leave the memory

#### Scenario: Replace an own picture
- **WHEN** the user replaces an own picture and closes the window
- **THEN** the copy of the former picture is deleted, unless another game uses it

### Requirement: Use the pictures window with the keyboard
Every action of the window SHALL work with the keyboard, and each picture SHALL have a name for assistive technology that also tells whether it is selected.

#### Scenario: Choose with the keyboard
- **WHEN** the user moves through the pictures with the arrow keys and presses Enter
- **THEN** the picture with the focus is chosen and keeps the focus

#### Scenario: Name of an artwork
- **WHEN** the focus is on the second artwork after the default
- **THEN** its name is "Artwork 2"
