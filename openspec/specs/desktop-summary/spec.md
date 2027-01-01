# desktop-summary Specification

## Purpose

Show what a month or a year of play was, counted on this computer from its own sessions, with a picture
that the user can keep or share.

## Requirements

### Requirement: A month or a year
The app SHALL have a page with the summary of a month or of a year. The user SHALL be able to change
between both and to go to the period before or after. The page SHALL stay between the period of the first
session here and the present one, and SHALL say when a period is not over.

#### Scenario: Present month
- **WHEN** the user opens the summary from Home
- **THEN** the present month shows with the words "so far"

#### Scenario: Limits
- **WHEN** the page shows the month of the first session on this computer
- **THEN** there is no way to an earlier month

#### Scenario: Empty period
- **WHEN** a period has less than one minute of play
- **THEN** the page says that there are no sessions in it

### Requirement: What the summary counts
The summary SHALL show the play time, the days played, the number of games, the new games, a bar for each
day or month, the six most played games and the longest session. It SHALL count only sessions that this
computer saw, and SHALL leave out hidden games and sessions under one minute. The page SHALL say where its
numbers come from.

#### Scenario: Other computers
- **WHEN** another computer of the account measured play time in the month
- **THEN** that time is not in the summary

#### Scenario: Hidden game
- **WHEN** the user hides a game while the page is open
- **THEN** its time, achievements and place in the list go away

#### Scenario: Open a diary
- **WHEN** the user chooses a game of the list
- **THEN** its diary opens, and going back returns to the summary

### Requirement: Each period gets its own part
A session over the edge of a day, a month or a year SHALL count in each of them with its own part. The days
SHALL follow the clock of the place, also when daylight saving time changes. A session that runs SHALL
count until now.

#### Scenario: Session over the end of a month
- **WHEN** a session began at 23:00 on 31 October and ended at 02:00 on 1 November
- **THEN** October gets one hour and November two

#### Scenario: Clock change
- **WHEN** a day has 25 hours because the clock went back
- **THEN** all play of that day counts for that day

### Requirement: Fair comparison
The page SHALL say how much more or less the user played than in the period before only when both periods
are whole. Otherwise it SHALL show only the time of the period before.

#### Scenario: Both months are whole
- **WHEN** November is over and this computer saw sessions since before October
- **THEN** the page says how much more or less than in October

#### Scenario: Month still runs
- **WHEN** the present month is on the page
- **THEN** the page tells the time of the last month without "more" or "less"

### Requirement: New games
A game SHALL count as new when its first session on this computer is in the period and the counter of its
store does not tell older play.

#### Scenario: Older play in the store
- **WHEN** the first session here was in the month and the store counts many hours more than all sessions
- **THEN** the game is not counted as new

### Requirement: Achievements of the period
The summary SHALL count the achievements that the stores date in the period, and SHALL name the rarest one
when its rarity is known. It SHALL say that they can come from another computer.

#### Scenario: Rarest achievement
- **WHEN** the user unlocked three achievements in the month and one is held by 0.4% of the players
- **THEN** the page counts three and names that one with its game and percentage

### Requirement: A picture of the period
The page SHALL offer to save a picture of the period to a file that the user chooses, and SHALL also offer
to copy the picture to the clipboard on Windows and Linux (directly from the running Wayland or X11 window on
Linux, falling back to `wl-copy` on Wayland and `xclip` on X11). The window
SHALL stay usable meanwhile, and the app SHALL say whether it worked. The app SHALL NOT send the picture anywhere.

#### Scenario: Save the picture
- **WHEN** the user chooses Save image for November 2026 and a file
- **THEN** the picture is in that file, and a message says so

#### Scenario: Cancel
- **WHEN** the user closes the window for the file
- **THEN** no picture is made and no error shows

#### Scenario: Copy on Linux
- **WHEN** the user chooses Copy image on Linux
- **THEN** the PNG picture is placed in the Wayland or X11 clipboard and a message says so

### Requirement: Offer the finished period
In the first seven days of a month, Home SHALL offer the summary of the last month after at least five hours
of play in it. In January it SHALL offer the last year instead after at least 20 hours. The offer SHALL go
away for that month when the user dismisses it or opens the offered summary.

#### Scenario: New month
- **WHEN** it is 2 December and the user played six hours in November
- **THEN** Home offers the summary of November

#### Scenario: Dismissed
- **WHEN** the user dismisses the offer and starts the app again
- **THEN** it does not come back in that month

#### Scenario: January
- **WHEN** it is 2 January and the user played 25 hours in the last year
- **THEN** Home offers the summary of the year

### Requirement: Nothing of the summary is kept
The summary SHALL be counted while its page is open, and SHALL be gone after it. A correction in the diary
SHALL change it.

#### Scenario: Corrected session
- **WHEN** the user makes a session of November shorter and opens November again
- **THEN** the summary has the new time
