# Spec Delta

## Purpose

Tell the user their habits, their long story with each game, their achievements and their backlog, counted on this computer from data that the app already keeps.

## ADDED Requirements

### Requirement: The Insights page
The app SHALL have a page named Insights with three parts: Stories, Achievements and Backlog. It SHALL work for an account, for a guest and without internet. Going back SHALL return to the page that opened it. The window SHALL stay usable while a part is counted.

#### Scenario: Open the page
- **WHEN** the user opens Insights
- **THEN** Stories shows a loading state and then its cards

#### Scenario: Another part
- **WHEN** the user chooses Backlog while Stories is still counted
- **THEN** Backlog opens, and the late answer for Stories does not replace it

#### Scenario: Cannot be read
- **WHEN** the data of a part cannot be read
- **THEN** the part says so and does not show zero as a result

### Requirement: What Insights counts
A play SHALL be all sessions of one entry with less than one minute between them. Plays under one minute SHALL NOT count. A session that runs SHALL count until its last check. Hidden games SHALL be in no card. Games that left the library SHALL count in the cards about the past. Two entries of one GameNode game SHALL be two games, except in Backlog clock.

#### Scenario: Session split after 24 hours
- **WHEN** a long session was split, with no time between its parts
- **THEN** it is one play and not a new start

#### Scenario: Hide a game
- **WHEN** the user hides a game and opens Insights
- **THEN** no card has its title, its time or its achievements

#### Scenario: Correct a session
- **WHEN** the user makes a session shorter or deletes it in the diary
- **THEN** the cards have the new time when the page opens again

### Requirement: Each card says where it comes from
Each card SHALL have a button that opens which time and which data it counts, and SHALL show the same words as a tooltip. A card with too little data SHALL say what it needs and how much is there, and SHALL NOT show a result. A card that leaves out games because a fact is missing SHALL give the number of games that it counts and the number that it leaves out.

#### Scenario: What a card counts
- **WHEN** the user presses the info button of Finish forecast
- **THEN** the card shows that it is an estimate, which play it uses, and how many games it counts and leaves out

#### Scenario: New user
- **WHEN** the user has two hours of play and opens Stories
- **THEN** Fingerprint says that it needs ten hours on 14 days, and shows no label

#### Scenario: Unknown lengths
- **WHEN** 126 of 210 unplayed games have no known length
- **THEN** Backlog clock shows 84 games and says that 126 more have no known length or play time

### Requirement: Gaming fingerprint
Stories SHALL show the play of the last 12 months for each weekday and hour, by the clock of the place. Each hour SHALL get its own part of a session. The label SHALL name the weekdays or the weekend, and the morning, afternoon, evening or night, with the most play for each hour of that time. It SHALL add a mood when one mood has at least half of the play and is known for at least half of it. The card SHALL need ten hours on 14 days.

#### Scenario: Session over several hours
- **WHEN** a session goes from 21:30 to 23:15 on a Sunday
- **THEN** Sunday gets 30 minutes at 21, 60 at 22 and 15 at 23

#### Scenario: Label
- **WHEN** the weekend nights have the most play for each hour and most of the play is in story games
- **THEN** the label says weekend nights and story

#### Scenario: Moods are not known
- **WHEN** GameNode knows the mood of games with a third of the play
- **THEN** the label has no mood

### Requirement: Game eras
Stories SHALL show the months of the history on this computer. A month with at least three hours SHALL belong to a game when that game has at least 40% of its play; otherwise it SHALL be a mixed month. Months of one game that follow each other SHALL be one era. A session over the end of a month SHALL give each month its part.

#### Scenario: Era of two months
- **WHEN** Hades has 60% of March and 45% of April
- **THEN** March and April are one era of Hades

#### Scenario: No game leads
- **WHEN** no game has 40% of a month with ten hours
- **THEN** the month is mixed

#### Scenario: Quiet month
- **WHEN** a month has two hours of play
- **THEN** it is quiet and ends an era

#### Scenario: Present month
- **WHEN** the present month is shown
- **THEN** it says "so far"

### Requirement: Relationships with games
Stories SHALL give one relationship to each game with at least three plays and two hours here. The first rule that fits SHALL decide: New, Finished, Honeymoon, Left behind, On and off, Steady. When the counter of the store tells more than 30 minutes of older play, New and Honeymoon SHALL NOT be used, and Left behind SHALL take the place of Honeymoon.

#### Scenario: New
- **WHEN** the first play was in the last 30 days
- **THEN** the relationship is New

#### Scenario: Finished
- **WHEN** the GameNode status is Finished and the last play is more than 30 days ago
- **THEN** the relationship is Finished

#### Scenario: Honeymoon
- **WHEN** the last play is more than 180 days ago and at least half of the time was in the first 14 days
- **THEN** the relationship is Honeymoon

#### Scenario: Left behind
- **WHEN** the last play is more than 180 days ago and less than half of the time was in the first 14 days
- **THEN** the relationship is Left behind

#### Scenario: On and off
- **WHEN** the last play is recent and there were two pauses of at least 60 days
- **THEN** the relationship is On and off

#### Scenario: Steady
- **WHEN** none of the other rules fits
- **THEN** the relationship is Steady

#### Scenario: One relationship
- **WHEN** the user chooses Steady above the games
- **THEN** only the steady games show, and the same choice again shows all games

### Requirement: Comebacks
Stories SHALL show the five newest comebacks. A comeback SHALL be a pause of at least 180 days between two plays of a game, with at least one hour of play in the 30 days from the return.

#### Scenario: Return to a game
- **WHEN** the user plays a game for six hours in the month after a pause of 412 days
- **THEN** the card tells the game, 412 days and six hours

#### Scenario: Short look
- **WHEN** the user opens a game for ten minutes after a year and does not play it again
- **THEN** it is no comeback

### Requirement: One more run
Stories SHALL show the three games that the user most often starts again within 15 minutes of the end of their last play, as a part of all plays of the game. A game SHALL need ten plays and two such starts.

#### Scenario: Start again
- **WHEN** 8 of 20 plays of a game began 1 to 15 minutes after the one before
- **THEN** the card shows 40% for that game

#### Scenario: Another game between
- **WHEN** the user plays another game for five minutes and returns within 15 minutes
- **THEN** the return counts as one more run

### Requirement: Achievement pace
Achievements SHALL count the dated unlocks of the connected accounts that are inside a play on this computer. It SHALL show the unlocks for each hour of play, the most play in one game between two of its unlocks, and the play with the rarest unlock of known rarity. Only games with such an unlock SHALL give hours. The card SHALL need ten unlocks.

#### Scenario: Pace
- **WHEN** games with 30 unlocks have 60 hours of play here
- **THEN** the pace is one unlock for each two hours

#### Scenario: Unlock on another computer
- **WHEN** a store gives an unlock at a time without a play here
- **THEN** it does not count

#### Scenario: Dry spell
- **WHEN** a game has nine hours of play between two unlocks, on several days
- **THEN** the dry spell is nine hours and not the days between them

#### Scenario: Several unlocks at the same second
- **WHEN** a store gives five unlocks with one time
- **THEN** five unlocks count, with no play between them

### Requirement: Finish forecast
Backlog SHALL estimate a finish date for each game in the library with a known main story length, play in the last 28 days and at least two hours in them. Games with the status Finished or Dropped SHALL be left out. The estimate SHALL use the shown play time and the pace of the last 28 days, and SHALL be named an estimate.

#### Scenario: Forecast
- **WHEN** a game of 30 hours has 20 hours, and 10 of them are from the last 28 days
- **THEN** the card gives the date that is 28 days from today

#### Scenario: Longer than the story
- **WHEN** the play time is already equal to the known length or more
- **THEN** the card says that the usual length is over, and gives no date

#### Scenario: Far away
- **WHEN** the date is more than a year from now
- **THEN** the card says more than a year, and gives no date

### Requirement: Drop-off point
Backlog SHALL show the middle value of the shown play time of games that the user stopped, by mood and by length. A stopped game SHALL have at least 30 minutes, a last play more than 90 days ago or the status Dropped, and not the status Finished or Ongoing. A group SHALL need five games. The words SHALL say where the user usually stops, and SHALL NOT say that a game was abandoned.

#### Scenario: Group with a result
- **WHEN** seven stopped story games have a middle play time of six hours
- **THEN** the card says that the user usually stops story games near six hours

#### Scenario: Small group
- **WHEN** only four stopped games are challenging
- **THEN** that group is not shown

#### Scenario: Game with two moods
- **WHEN** a game is both a story and an action game
- **THEN** it counts in both groups

### Requirement: Disk rent
Backlog SHALL show the installed games with a known size and their play here in the last 90 days: the GB for each hour, or that there was no play. It SHALL give the total size of games without play. A game that the app first saw less than 14 days ago SHALL be left out. The card SHALL need 90 days since the first session here. It SHALL NOT remove a game.

#### Scenario: Game with play
- **WHEN** a game has 60 GB and 20 hours in the last 90 days
- **THEN** the card shows 3 GB for each hour

#### Scenario: Game without play
- **WHEN** a game has 120 GB and no play here in the last 90 days
- **THEN** it is in the group without play, the largest first, and its 120 GB are in the total

#### Scenario: Played on another computer
- **WHEN** the store counter has a date in the last 90 days, but there is no session here
- **THEN** the game is not in the group without play and counts among those left out

### Requirement: Backlog clock
Backlog SHALL add the main story lengths of the unplayed games of the library, one time for each GameNode game, and SHALL divide them by the pace of the last 12 weeks, or of the time since the first session when that is shorter. A game SHALL be unplayed when all its entries have a known play time of zero. Finished and Dropped games SHALL be left out. The card SHALL need 28 days since the first session and one hour each week.

#### Scenario: Time for the backlog
- **WHEN** unplayed games need 520 hours and the pace is five hours each week
- **THEN** the card says about two years

#### Scenario: Same game in two stores
- **WHEN** an unplayed game is in the library from two stores
- **THEN** its length counts one time

#### Scenario: Unknown play time
- **WHEN** a store did not give the play time of a game
- **THEN** the game is left out and counts among those left out

#### Scenario: Few games now
- **WHEN** the pace is less than one hour each week
- **THEN** the card says that there is too little play for an estimate

### Requirement: Games that left the library
A game that is no longer in the library SHALL show its kept title and a placeholder in the place of a missing cover. It SHALL open no diary. The user SHALL be able to leave it out of the statistics, which hides it, and SHALL be able to take that back from the message.

#### Scenario: Leave out
- **WHEN** the user chooses Leave out of statistics for a removed game
- **THEN** it leaves Insights and the summary, its sessions stay, and a message offers Undo

### Requirement: Insights stay on this computer
The app SHALL count Insights without a network request and SHALL send nothing of it. It SHALL keep no result in the data or the log. When the page closes, its results SHALL leave the memory.

#### Scenario: Sync is on
- **WHEN** Sync with GameNode is on and the user opens each part
- **THEN** no request is made because of Insights

#### Scenario: Close the page
- **WHEN** the user goes to another page
- **THEN** the app holds no result of Insights

### Requirement: Read the cards without colour or a mouse
Each chart SHALL give its values also as text for a screen reader, and colour SHALL NOT be the only sign of a value or a relationship. Each relationship SHALL have a colour, a symbol and a name. The parts, the cells of the fingerprint and the games SHALL be usable with only the keyboard, also those below the edge of the window. All words SHALL be in English and Brazilian Portuguese.

#### Scenario: Cell with the keyboard
- **WHEN** the user moves to Sunday at 22 with the arrow keys
- **THEN** the page tells the weekday, the hour and the play time as text
