# Spec Delta

## ADDED Requirements

### Requirement: The question about the achievements of a local game

An extension with the permission `achievements.local` SHALL answer `achievements.local` for one DRM-free game. The
question SHALL give what the application knows of the game and SHALL carry no session. Only a plugin that comes with the
application SHALL have this permission.

#### Scenario: Question
- **WHEN** the application asks about a game
- **THEN** the question has its folder, its program, its places for user data, the ids by store number, the language and
  the files that the last answer named

#### Scenario: Files found
- **WHEN** the extension finds achievement files
- **THEN** the answer has the achievements, the id that was used, the files, and whether the list is the full one

#### Scenario: Nothing found
- **WHEN** no file is found
- **THEN** the answer says that nothing is known, and this is not a failure

#### Scenario: Plugin of others
- **WHEN** a package that does not come with the application asks for `achievements.local`
- **THEN** its manifest is refused

### Requirement: The question about the public achievement list

A provider with `achievements.read` MAY answer `achievements.list` with the achievements that its store publishes for one
game id. The question SHALL carry the id and the language and no session, and the answer SHALL carry no unlock.

#### Scenario: Without a sign-in
- **WHEN** the store has no connected account and the application asks for a public list
- **THEN** the provider answers with ids, names, descriptions, hidden flags, icons and rarity

#### Scenario: The store has no list
- **WHEN** the store knows no achievements for the id
- **THEN** the answer says that nothing is known

#### Scenario: Provider without the question
- **WHEN** a provider does not support `achievements.list`
- **THEN** it refuses with `unsupported`, and its other achievements work as before
