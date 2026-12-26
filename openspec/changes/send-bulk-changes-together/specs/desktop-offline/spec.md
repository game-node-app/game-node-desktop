# Spec Delta

## ADDED Requirements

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
