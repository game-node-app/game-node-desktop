# desktop-offline Specification

## Purpose

Let the user go on with their GameNode library without a connection: changes are saved on this computer first and reach
GameNode later.

## Requirements

### Requirement: Changes are saved before they are sent
The application SHALL save an addition, a status, a collection change and a rating on this computer before it sends them, and SHALL show them at once. A change SHALL stay until GameNode has it, refuses it, or the user takes it back, also when the application closes.

#### Scenario: Restart without a connection
- **WHEN** the user changes a status and a rating offline and starts the application again, still offline
- **THEN** the account, both changes and their number are shown

#### Scenario: Connection is back
- **WHEN** GameNode can be reached again
- **THEN** the changes are sent without an action of the user, and none waits any more

### Requirement: A change goes on top of the present entry
The application SHALL keep one wish per game, and a later wish SHALL win over an earlier one for the same field. Before a write it SHALL read the entry that GameNode has now and put the wish on it. It SHALL write nothing when the entry already fits.

#### Scenario: Changed on the web in the meantime
- **WHEN** the user sets Finished offline and adds the game to a collection on the website
- **THEN** the entry ends as Finished and in that collection

#### Scenario: Lost answer
- **WHEN** GameNode saved an addition but its answer was lost
- **THEN** the next try finds the entry and makes no second one

#### Scenario: Entry is gone
- **WHEN** a status waits for a game whose entry was removed at GameNode
- **THEN** the change goes away and no entry is made

### Requirement: Changes of many games go together
A status or a collection that the user sets for two or more library games in one action SHALL go to GameNode in groups of up to 1,000 games. A group SHALL follow the same rules as one change: saved first, put on the entries that GameNode has now, and harmless when it is sent twice. GameNode makes no entry in the feed and gives no XP for a group. A change that the user made for one game SHALL go by itself, with its feed entry and XP, also when several such changes waited, and also when it is joined with a change of many games. The application SHALL remember after a restart which changes were made for many games.

#### Scenario: Many games
- **WHEN** the user sets Finished for 1,260 library games
- **THEN** GameNode gets at most ten requests, every game becomes Finished, and one notification tells the number

#### Scenario: Single changes that waited
- **WHEN** the user changes three games one after the other offline, and GameNode can be reached again
- **THEN** each change goes by itself and keeps its feed entry and XP

#### Scenario: Lost answer for a group
- **WHEN** GameNode changed a group but its answer was lost
- **THEN** the changes stay, and the next try reads the entries, finds them done and writes them no second time

#### Scenario: The line drops between two groups
- **WHEN** the first group is confirmed and the second one gets no answer
- **THEN** the notification counts the first group as changed and the second one as saved for later

#### Scenario: GameNode refuses a group
- **WHEN** GameNode refuses a group
- **THEN** the application tries one game of it by itself, and only when that is refused too do the same changes of the other games go away; otherwise they go one at a time

#### Scenario: A server without groups
- **WHEN** GameNode does not know the request for a group
- **THEN** the games go one at a time and none is lost

### Requirement: No answer is not a refusal
Without an answer, or with status 408, 425, 429 or 5xx, the application SHALL keep the change and SHALL wait longer before each new try. When GameNode refuses a change, the application SHALL drop it, show the value of GameNode and tell the user.

#### Scenario: Server error
- **WHEN** GameNode answers a status change with 503
- **THEN** the change stays, and it is sent later

#### Scenario: Refusal
- **WHEN** GameNode refuses a status change
- **THEN** the entry shows the status of GameNode, and a message tells the failure

### Requirement: Waiting changes belong to their account
Waiting changes SHALL belong to the account that made them. They SHALL stay on this computer after a sign-out or an expired session, SHALL NOT show or be sent for another account, and SHALL be sent after the same account signs in again.

#### Scenario: Session ends while a change waits
- **WHEN** GameNode refuses the session before a waiting change was sent, and the user signs in again
- **THEN** the change is sent

### Requirement: The connection is known from real requests
A request without an answer SHALL lead to one check of GameNode, and only its failure SHALL make the application offline. While offline it SHALL check again after waits that grow to about 5 minutes, and soon after the window opens or the user chooses Try now. While GameNode answers, it SHALL NOT poll.

#### Scenario: One bad moment
- **WHEN** one request has no answer and the check after it succeeds
- **THEN** the application does not call itself offline

#### Scenario: Try now
- **WHEN** the user chooses Try now while offline
- **THEN** the application checks GameNode without waiting for the next planned check

### Requirement: Waiting changes are visible
While offline, a signed-in user SHALL see that GameNode cannot be reached and how many changes wait, with Try now. The details of a game with a waiting change SHALL say so and SHALL offer to take the change back, unless its write is already on the way.

#### Scenario: Take a change back
- **WHEN** the user undoes a waiting status in the details
- **THEN** the last known status shows again and nothing is sent

### Requirement: What needs a connection says so
Signing in, connecting a store, the catalog search, matching, creating a collection, sending captures, and undoing an addition that GameNode has SHALL need a connection. The application SHALL NOT keep them for later, and SHALL say why they are unavailable or that they failed.

#### Scenario: New collection offline
- **WHEN** the user creates a collection without a connection
- **THEN** an error shows and the typed name stays
