# Spec Delta

## ADDED Requirements

### Requirement: The SDK finds real folders and files

The SDK SHALL offer a function that gives the real path of a folder and one that gives the real path of a
file, with every link followed. Each SHALL give an empty text when the path is missing, is something
else, or is a link that is broken or leads back to itself.

#### Scenario: Linked folder
- **WHEN** a plugin asks for the real folder of a link to a folder
- **THEN** it gets the path of the folder that the link names

#### Scenario: Nothing usable
- **WHEN** the path is a broken link, a loop of links, or a file where a folder is asked for
- **THEN** the plugin gets an empty text and no failure

#### Scenario: Path for the user on Windows
- **WHEN** the system gives a real path that starts with `\\?\`
- **THEN** the plugin gets the usual form of the path, without that start
