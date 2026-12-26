# desktop-home Specification

## Purpose

Give the user a first page that answers "what do I play now": the game to go on with, a draw between
the installed games, the last seven days and the last sessions. The page also guides a user whose
library is still empty.

## Requirements

### Requirement: Continue the last game
Home SHALL show first the game that was played last and is still installed, without hidden games. It
SHALL offer to play it, to open its diary and to show its details. It SHALL tell the last session and
the total play time when they are known. A game that runs SHALL show as running and SHALL have no
play button.

#### Scenario: Last game
- **WHEN** the user played two installed games and opens Home
- **THEN** the one that was played last is at the top, with Play, Game diary and See details

#### Scenario: Last game was uninstalled
- **WHEN** the game that was played last is not installed any more
- **THEN** Home offers the last played game that is still installed

#### Scenario: Another computer played later
- **WHEN** GameNode tells that another computer played the game after the last session here
- **THEN** Home does not show the length of the older session as the last one

### Requirement: Draw a game
Home SHALL draw one installed game and SHALL keep it until the user asks for another one or it does
not fit any more. The draw SHALL leave out hidden, running and finished games, and the last played
game when there are others. A program without a GameNode match SHALL be drawn only when no matched game
can be. Every fitting game SHALL come once before one comes again.

#### Scenario: Draw another
- **WHEN** five games fit and the user chooses Draw another four times
- **THEN** each of the five games was shown once

#### Scenario: Finished game
- **WHEN** an installed game has the status Finished on GameNode
- **THEN** it is not drawn

#### Scenario: Reason
- **WHEN** a game is drawn
- **THEN** the card says why it may be a good one, for example that the user planned to play it or has
  not played it for a long time

### Requirement: Choose by mood and length
The draw SHALL offer the moods relax, story, challenge and action, and the lengths up to 10 hours, 10
to 30 hours and more than 30 hours. Both choices SHALL apply together, from the genres and lengths that
GameNode tells. A game whose genres or length are not known SHALL NOT fit a choice that needs them.

#### Scenario: Mood and length
- **WHEN** the user chooses Relax and More than 30 h
- **THEN** only installed games that fit both are drawn, with the hours to finish the drawn one

#### Scenario: Nothing fits
- **WHEN** no installed game fits the choices
- **THEN** the card says so and offers to remove each choice

#### Scenario: Still learning
- **WHEN** GameNode did not tell the genres and lengths of the installed games yet
- **THEN** the card says that the app is learning about the games

### Requirement: The last seven days
Home SHALL show the play time of each of the last seven days as bars, with today last, and their sum. It
SHALL count the sessions that this computer saw. A session over midnight SHALL count for both days.
Hidden games and sessions under one minute SHALL be left out. The card SHALL lead to the summary of the
month.

#### Scenario: Session over midnight
- **WHEN** a session began at 23:00 yesterday and ended at 01:00 today
- **THEN** yesterday and today each get one hour of it

#### Scenario: No session
- **WHEN** this computer has no session of a visible game
- **THEN** Home shows no card for the week

### Requirement: Recent games and sessions
Home SHALL show up to twelve games that were played before the last one, the newest first, and the last
sessions on this computer. A recent game SHALL open in the library. A session SHALL open the diary of its
game.

#### Scenario: Open a session
- **WHEN** the user chooses a session on Home
- **THEN** the diary of that game opens, and going back returns to Home

#### Scenario: Hidden game
- **WHEN** the user hides a game that was played recently
- **THEN** it is in neither the recent games nor the sessions

### Requirement: First run
With an empty library, Home SHALL offer the steps to sign in, to connect a store and to add a DRM-free
folder. With games but none to go on with, it SHALL tell how many games are installed, and in which
stores. While the saved library is read and while the first scan runs, it SHALL show the scan and SHALL
NOT say that the library is empty.

#### Scenario: Saved library is still read
- **WHEN** the window is open before the saved library is read
- **THEN** Home shows the scan with waiting stores, and not the first steps

#### Scenario: Empty library
- **WHEN** the scan ended and found no game
- **THEN** Home shows the steps and a way to scan again

#### Scenario: Games without play
- **WHEN** the scan found twelve installed games and none was played
- **THEN** Home says that twelve games were found, and offers to see them, to search another folder or to
  connect a store

### Requirement: Messages on Home
Home SHALL show the same message of attention as the library, for example a store sign-in that ended or a
new version of the app, with its actions. The message SHALL float over the lower edge of the page and
SHALL NOT move its content.

#### Scenario: Message and month
- **WHEN** a store sign-in ended and the summary of the last month is ready
- **THEN** Home offers the summary and shows the message of the store, and nothing moves when the message goes

### Requirement: Home fits the window
Home SHALL place its parts in one, two or three columns by the width of the window, and SHALL NOT stretch
them over a very wide window.

#### Scenario: Wide window
- **WHEN** the window becomes wide enough for two columns
- **THEN** the draw and the week stand beside the last game instead of below it
