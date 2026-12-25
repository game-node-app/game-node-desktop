# desktop-measured-playtime Specification

## Purpose

Bring to the GameNode profile the play time that this app measured for games whose store has no counter, and show
the time of the other computers of the account. Single sessions stay on this computer.

## Requirements

### Requirement: Only games without a counter
The app SHALL send measured totals for DRM-free games and for games of stores without a play time counter, when they
are matched. It SHALL NOT send measured time of a store with a counter, also when that store has no account here or
the user chose the internal play time source.

#### Scenario: DRM-free game
- **WHEN** the user plays a matched DRM-free game for an hour and the sync is on
- **THEN** its new total goes to GameNode after the session ends

#### Scenario: Store with a counter
- **WHEN** the user plays a game of a store that counts the time
- **THEN** the measured time of that game stays on this computer

#### Scenario: DRM-free game from a store folder
- **WHEN** a DRM-free game took the place of a library entry whose store counts the time
- **THEN** its measured time stays on this computer

### Requirement: Games that stay local
A plugin SHALL be able to mark a game whose time GameNode gets in another way. The measured time of such a game SHALL
stay on this computer. A total that was sent before the mark SHALL be withdrawn.

#### Scenario: Game gets the mark
- **WHEN** a game with a total on GameNode is marked by its plugin
- **THEN** the total is taken back from GameNode, and the sessions stay here

### Requirement: What is sent
For each game the app SHALL send the GameNode game, the platform PC, the total of the ended sessions, the first start
and the last end, with a random id for the data folder and a key for the entry. It SHALL NOT send single sessions,
paths, names of programs, the name of the store or the name of the computer.

#### Scenario: Request
- **WHEN** a total is sent
- **THEN** the request tells neither the title nor the store nor the key of the library entry

### Requirement: Totals follow the sessions
The app SHALL send whole totals, so that sending one again changes nothing. A corrected session SHALL correct the
total. Another match SHALL move the time to the other game. A game that lost its match, was removed from the library or
has no sessions any more SHALL lose its total on GameNode.

#### Scenario: Shorter session
- **WHEN** the user makes a session shorter in the diary
- **THEN** GameNode gets the lower total

#### Scenario: Another match
- **WHEN** the user matches the entry with another game
- **THEN** the time goes to that game and leaves the first one

#### Scenario: Store is turned off
- **WHEN** the user turns the plugin of a store off
- **THEN** the totals of its games stay on GameNode as they were

### Requirement: Consent for measured time
Measured time SHALL go only while Sync with GameNode is on and its explanation was answered. A user who agreed to an
older explanation without measured time SHALL first get a note, with the choice to keep the sync on or to turn it off.
No measured total SHALL go before the answer.

#### Scenario: Older consent
- **WHEN** the user agreed to the sync before measured time existed and a total is waiting
- **THEN** a note explains it, and nothing of it is sent until the user answers

#### Scenario: Note closed
- **WHEN** the user closes the note without an answer
- **THEN** nothing is sent, and the note comes again at the next start

#### Scenario: Sync turned off
- **WHEN** the user turns the sync off
- **THEN** no more totals are sent, and what is on the profile stays there

### Requirement: Time of other computers
The app SHALL read the measured totals of the other computers of the account and SHALL add them to the play time of the
game. It SHALL show the time only once when several entries have the same game, and SHALL tell it apart in the details.
It SHALL keep it for use offline and SHALL NOT send it back.

#### Scenario: Two computers
- **WHEN** this computer measured 10 minutes and another one 90 minutes
- **THEN** the library shows 1 h 40 min, and the details tell both parts

#### Scenario: Same game in two entries
- **WHEN** a DRM-free entry and a store entry have the same game
- **THEN** only one of them gets the time of the other computers

#### Scenario: Pages about this computer
- **WHEN** the user opens the diary or the summary
- **THEN** the time of other computers is not in it

### Requirement: After a restore
After the user goes back to a copy of the data, the app SHALL make the totals of this computer on GameNode follow that
copy. It SHALL send its totals again and SHALL withdraw those that the copy does not know. The totals of other computers
SHALL stay.

#### Scenario: GameNode has more
- **WHEN** GameNode has 15 minutes of a game and the restored data has 5
- **THEN** GameNode has 5 minutes after the next sync

#### Scenario: Start with empty data
- **WHEN** the user starts with empty data
- **THEN** the old totals stay on the profile and count as those of another computer

### Requirement: Servers and failures
The app SHALL ask GameNode for the measured totals before it sends some, once a day and with Sync now. A server that does
not know measured time SHALL cause no error. After a failure the app SHALL show that the sync has a problem and SHALL try
again later. A game that GameNode does not know SHALL NOT stop the others.

#### Scenario: Older server
- **WHEN** the server has no measured time
- **THEN** the time waits on this computer, and no error shows

#### Scenario: Unknown game
- **WHEN** GameNode does not know one of three games
- **THEN** the other two totals are taken, and the third is tried again after a day or with Sync now

#### Scenario: Server is down
- **WHEN** GameNode cannot take a total
- **THEN** the app tries again some minutes later, also after a restart
