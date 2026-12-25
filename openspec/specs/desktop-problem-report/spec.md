# desktop-problem-report Specification

## Purpose

Help the user to report a problem with useful facts and without personal data. The user reads the exact text
first and decides what to do with it.

## Requirements

### Requirement: The app sends nothing
The app SHALL prepare the report on this computer and SHALL NOT send it anywhere. The user SHALL copy the text.
The app SHALL offer to open the page for reports in the browser, and the address SHALL have nothing of the report
in it.

#### Scenario: Open the page
- **WHEN** the user chooses to open the report page
- **THEN** the browser opens the page with an empty report, and no text of the report was sent

### Requirement: The user sees the exact text
The window SHALL show the whole report as it will be copied. Copy SHALL be off until the text is complete. The
app SHALL say when the copy failed.

#### Scenario: Copy the report
- **WHEN** the user chooses Copy report
- **THEN** the clipboard has the lines that the window shows and nothing more

#### Scenario: Log is still read
- **WHEN** the window opens and the log was not read yet
- **THEN** the report cannot be copied yet

### Requirement: What the report tells
The report SHALL have the version of the app, the system, the language, whether an account is signed in, the
state of the saved data and of its copies, and the state of the stores and plugins. It SHALL have the last 100
lines of the log when the user leaves that part on.

#### Scenario: Without the log
- **WHEN** the user takes the log lines out
- **THEN** the report has only the facts

#### Scenario: Log cannot be read
- **WHEN** the log file cannot be read
- **THEN** the report says so, and its facts can still be copied

### Requirement: Personal data goes away
The log lines SHALL lose folders and names of users, names and ids of accounts, e-mail addresses, ids of games,
tokens, passwords, cookies and the parameters of addresses. This SHALL work for every way that they are written,
such as other separators, capitals or encoded characters. In doubt, a word SHALL go.

#### Scenario: Home folder
- **WHEN** a log line has the home folder of the user, with `/` or `\`
- **THEN** the report shows `<home>` in its place

#### Scenario: Another person of the computer
- **WHEN** a log line has the folder of another user
- **THEN** the name of that user is not in the report

#### Scenario: Token in an address
- **WHEN** a log line has an address with a token
- **THEN** the token is not in the report

#### Scenario: Normal line
- **WHEN** a log line has no personal data
- **THEN** it stays as it is

### Requirement: Names of games need consent
The names of games SHALL be removed from the log lines unless the user chooses to keep them. The choice SHALL be
off each time the window opens.

#### Scenario: Default
- **WHEN** the window opens and a log line has the name of a game of the library
- **THEN** the report shows `<game>` in its place

#### Scenario: User keeps the names
- **WHEN** the user chooses to keep the names of games
- **THEN** the report is made again with them, and other personal data is still removed

### Requirement: The user is warned
The window SHALL say what was removed, and that the names of other folders can stay, so that the user reads the
text before sharing it.

#### Scenario: Read first
- **WHEN** the window opens
- **THEN** it asks the user to read the text before sharing it
