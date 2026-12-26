# desktop-plugin-development Specification

## Purpose

Let an author write a plugin for GameNode Desktop: in Blood with `gn.plugin_sdk`, or in any
language that reads and writes lines of text, then pack, sign and test it with the programs of this
repository.

## Requirements

### Requirement: Blood, with the SDK

An author SHALL be able to write a plugin in Blood with `gn.plugin_sdk`. A provider SHALL give
`scan` and may give the other operations of `Store`; a plugin that answers other messages SHALL use
`Plugin`. The SDK SHALL hold the loop that reads the line, answers and ends when the input closes.

#### Scenario: A provider in Blood
- **WHEN** a package declares a layer of `gn.plugin_sdk.Store` with `scan` and starts
  `gn.plugin_sdk.serve`
- **THEN** the application can scan that store

#### Scenario: An operation that a store does not have
- **WHEN** a provider does not give `owned`
- **THEN** the SDK answers `unsupported` and the rest of the store works

### Requirement: Any language

A plugin MAY be written in any language, because the protocol SHALL be one JSON object per line of
UTF-8 on standard input and output. The repository SHALL document the messages, the events, the
time limits, the limits and the error codes without requiring the reader to open the Blood code.

#### Scenario: A plugin in another language
- **WHEN** a program reads its standard input line by line and writes answers to standard output
- **THEN** it works as a plugin, given the manifest and the signature

#### Scenario: Output that is not a message
- **WHEN** a program writes a line to standard output that is not a message
- **THEN** the application refuses that line and the question fails

### Requirement: Examples that run

The repository SHALL hold a provider example and an extension example, in
`examples/plugins/shelf` and `examples/plugins/diary`, and a check that packs them and runs them
with the whole engine and a made-up account.

#### Scenario: The examples
- **WHEN** a person runs `scripts/gnb test example.shelf` and `scripts/gnb plugin-test`
- **THEN** the example provider finds the games of a folder and the example extension counts
  sessions with its settings form

### Requirement: A manifest for the package

A package SHALL have a `plugin.json` with an id such as `com.example.shelf`, a kind, a version of
three numbers, a range of versions of the messages, the targets with their entrypoint, the
publisher key, a license with at least one file, and the permissions. An unknown field SHALL be an
error.

#### Scenario: A version with two numbers
- **WHEN** a manifest declares `1.0`
- **THEN** it is refused and the code names the version

#### Scenario: An id of the application
- **WHEN** a package that the user installs uses an id under `org.gamenode.`
- **THEN** it is refused as reserved

#### Scenario: A license without a file
- **WHEN** a package that the user installs names no file of its license
- **THEN** it is refused

### Requirement: Pack, sign and check with `gnplugin`

The repository SHALL hold `gnplugin`, which makes a key, packs a folder into a `.gnplugin`, makes a
bundle of packages, makes a signed update list, and checks a package by reading it.

#### Scenario: A new key
- **WHEN** a person runs `gnplugin keygen key.json`
- **THEN** it writes a private key that only that user may read, and prints the public key that the
  manifest needs

#### Scenario: Pack
- **WHEN** a person runs `gnplugin pack FOLDER shelf.gnplugin --key key.json`
- **THEN** the package holds the folder, `integrity.json` and the signature, and the command prints
  what it read

#### Scenario: Check a package
- **WHEN** a person runs `gnplugin verify shelf.gnplugin`
- **THEN** it prints the parts, their publisher and systems, and the SHA-256 of the file, or why
  the package is not accepted

### Requirement: A plugin that comes with the application

A plugin that comes with the application SHALL be a package in `packages/plugin_NAME` with a
`plugin.json` of an `org.gamenode.` id, and the build SHALL place it in the `plugins` folder beside
the program. The engine, the contract and the screens SHALL need no change for it.

#### Scenario: A new bundled plugin
- **WHEN** a folder `packages/plugin_example` has a `plugin.json` of this system
- **THEN** the build packs it into `plugins`, and the application reads it at the next start

#### Scenario: A platform without it
- **WHEN** a bundled plugin names only Windows and the build is for Linux
- **THEN** it is not placed and the application does not load it

### Requirement: The documentation is the guide

`docs/plugins.md` SHALL describe the kinds, the messages, the permissions, the manifest, the
packing and the update list, and SHALL be kept true when the protocol changes. This specification
SHALL NOT repeat its tables.

#### Scenario: A new message
- **WHEN** the application adds a method
- **THEN** the guide and the list of permissions of the guide are updated in the same change as
  the specification

#### Scenario: A reader without the repository
- **WHEN** a person reads only the guide
- **THEN** they can write, pack, install and update a plugin without reading the Blood code

### Requirement: The ids of the application are reserved

A package or a bundle that the user installs SHALL NOT have the id `org.gamenode` or an id below it. The application SHALL
refuse it with the code `reserved`.

#### Scenario: The id of the application itself

- **WHEN** a package that the user installs has the id `org.gamenode`
- **THEN** it is refused as reserved

#### Scenario: An id with another name

- **WHEN** a package that the user installs has the id `org.gamenodes.shelf`
- **THEN** the id is accepted
