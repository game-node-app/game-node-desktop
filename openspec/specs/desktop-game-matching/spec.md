# desktop-game-matching Specification

## Purpose

Link each detected game to the GameNode game it is, automatically by store id where GameNode knows the store and by the user's choice otherwise, so covers and GameNode actions work for it.

## Requirements

### Requirement: Automatic match by store id
For a store whose manifest names an external `category`, the application SHALL look up its detected ids with the external-game lookup of GameNode, in batches within the limits of the server and a few at a time. Each answer SHALL be kept when it arrives, also when other batches fail; an id without a game is an answer too. With `uid_field`, the id SHALL come from that field of the record; with `category_field`, the category SHALL come from the record too. An id that maps to exactly one game SHALL be matched to it.

#### Scenario: Steam game known to GameNode
- **WHEN** a scan detects a Steam app id that GameNode maps to one game
- **THEN** the entry is matched to that game and shows its title and cover

#### Scenario: Categories of the bundled stores
- **WHEN** the manifests of the bundled stores are read
- **THEN** Steam names category 1, GOG 5, Xbox 11 with the id in `store_id`, and Epic Games 1001 with the id in `namespace`

#### Scenario: Launcher with games of several stores
- **WHEN** Heroic or Lutris reports a game with the category and the id of its own store in the record
- **THEN** the game is looked up under that category, and a game without the two values stays unmatched until the user chooses a game or a suggestion by title

#### Scenario: Large library
- **WHEN** a scan detects more Steam games than one lookup request accepts
- **THEN** all of them are looked up across several requests

#### Scenario: Store id maps to several games
- **WHEN** the lookup returns more than one GameNode game for one store id
- **THEN** the entry is not matched automatically and the match dialog lists those games first

### Requirement: Search for unmatched games
An entry without a match SHALL offer a match dialog that searches GameNode's existing game search, prefilled with the detected title. Each option SHALL show the title, release year, platforms when known, cover and a confidence percentage scored like match suggestions. Selecting an option SHALL preview it with the reasons for its confidence. The entry SHALL change only when the user confirms Match. The user SHALL be able to edit the query.

#### Scenario: Match by hand
- **WHEN** the user opens Match on an unmatched game, selects a search result and confirms Match
- **THEN** the entry is matched to that game and its cover is downloaded

#### Scenario: Selecting does not match
- **WHEN** the user selects an option and then cancels or closes the dialog
- **THEN** the entry keeps its current match

#### Scenario: Candidates come first and the best is preselected
- **WHEN** the server mapped the store id to several games and the dialog opens
- **THEN** those games are listed first, ordered by confidence, and the current match, or else the most confident option, is selected and previewed

#### Scenario: Confidence reasons
- **WHEN** the user selects an option whose title is 96% similar, whose release year equals a year in the detected name or path, and which the server offered for the store id
- **THEN** the preview lists a similar title with its percentage, the same release year, and a recognized store id as positive reasons

#### Scenario: Year differs
- **WHEN** a year was detected and the selected option was released in another year
- **THEN** the preview lists the different release year as a warning reason

#### Scenario: Search fails
- **WHEN** the search request fails or times out
- **THEN** the dialog shows a localized error and the entry keeps its current state

### Requirement: Change or clear a match
The user SHALL be able to change any entry's match, automatic or chosen, and to mark an entry as having no GameNode game. The detail pane SHALL show whether the current match was automatic or chosen.

#### Scenario: Replace a wrong automatic match
- **WHEN** the user picks another game for an automatically matched entry
- **THEN** the entry uses the chosen game from then on

#### Scenario: Mark as not on GameNode
- **WHEN** the user marks an entry as having no GameNode game
- **THEN** the entry stays unmatched, playable, and is not matched automatically again

### Requirement: The user's choice wins
A match or no-match chosen by the user SHALL NOT be replaced by a later automatic lookup. Automatic matches without a user choice SHALL be refreshed by later lookups. A failed lookup SHALL NOT change any match. After a lookup without an answer, the application SHALL ask for the ids that are left after waits that grow to about 5 minutes and that differ between computers, one batch first, and SHALL go on at once when the connection is back. It SHALL NOT ask before a time that GameNode named. A batch that GameNode refuses SHALL NOT hold up the others, and SHALL wait for the next scan after a few tries.

#### Scenario: Rescan after a manual pick
- **WHEN** the user picked a match and a later lookup returns a different game for that store id
- **THEN** the user's pick is kept

#### Scenario: Lookup fails
- **WHEN** one lookup request of many fails
- **THEN** existing matches and the answers of the other requests are kept, and the ids of the failed request are asked for again without a scan

#### Scenario: Connection lost during the first match
- **WHEN** the connection is lost for some seconds while a large library is matched
- **THEN** matching goes on from where it stopped soon after the connection is back

#### Scenario: Too many requests
- **WHEN** GameNode answers a lookup with 429 and a time to wait
- **THEN** no lookup is sent before that time, also when a scan ends in the meantime

### Requirement: Matches belong to the account
Matches chosen by the user SHALL be stored per GameNode account. Another account signed in on the same PC SHALL NOT see or use them, and SHALL get its own automatic matches.

#### Scenario: Another account signs in
- **WHEN** user A picked matches, signs out, and user B signs in on the same PC
- **THEN** B's library has none of A's chosen matches

#### Scenario: A guest signs in
- **WHEN** a guest picked matches and then signs in to an account
- **THEN** the choices go to that account, and a choice that the account already has for an entry stays

#### Scenario: Same account signs in again
- **WHEN** user A signs out and later signs in again on the same PC
- **THEN** A's chosen matches are restored

### Requirement: Matching needs a connection
Lookups by store id and searches by title SHALL be sent with a verified session or as a guest. With a session that is not verified, or without a connection, entries SHALL keep their stored matches, and the match actions SHALL explain why they are unavailable.

#### Scenario: Offline start with a cached library
- **WHEN** the application opens the cached library while GameNode is unreachable
- **THEN** stored matches and covers are shown, Match is disabled with an explanation, and lookups resume after the session is verified

#### Scenario: Match without an account
- **WHEN** a guest opens Match on an entry and confirms a search result
- **THEN** the entry is matched to that game in the guest library

#### Scenario: Automatic match without an account
- **WHEN** a guest has a game whose store id GameNode maps to one game
- **THEN** the store id is looked up and the entry is matched to that game

### Requirement: What matching sends
For a signed-in user or a guest, matching SHALL send the store ids of the visible store games. For both, it SHALL send the title of each DRM-free game, of each game found in a watched folder, and of an unmatched game that the user selects or matches by hand. It SHALL NOT send paths.

#### Scenario: Signed-in user
- **WHEN** a signed-in user has store games whose ids can be looked up
- **THEN** their ids are sent, and their titles only when such a game has no match and the user selects it or opens Match

#### Scenario: Guest
- **WHEN** a guest has twenty installed store games without a match
- **THEN** their ids are sent in the lookup, without their titles

#### Scenario: Game found in a watched folder
- **WHEN** a watched folder has a program with strong evidence for the title of exactly one game in the save list
- **THEN** the application adds the game and sends its title, with or without an account, before the user reviews it
- **AND** nothing is sent about the other folders and programs

#### Scenario: DRM-free game
- **WHEN** the save list knows store ids for a DRM-free game and their stores have a configured `save_list` mapping
- **THEN** its title and these ids are sent, with or without an account

### Requirement: Infer a title before asking for a match
For DRM-free entries, the application SHALL attempt title inference from executable product metadata, meaningful executable names and installation context, enriched by manifest evidence when available. Generic engine, launcher and maintenance names SHALL not establish an identity. A program name without agreeing product, description or manifest evidence SHALL NOT establish a strong identity when the installation folder is meaningful, is not a generic container or platform folder (such as `Games`, `bin` or `x64`) and is unrelated to the program name (after `words` without spaces, neither contains the other); a folder name with fewer than two letters or digits after `words` (or none), a related folder, or agreeing product, description or manifest evidence SHALL keep the program name strong. It SHALL retain the detected title separately from the catalog title and allow the user to edit it.

#### Scenario: Product metadata identifies the game
- **WHEN** `game.exe` has a meaningful product title supported by its installation context
- **THEN** that title is used for the first catalog lookup without asking the user to type it

#### Scenario: Useful executable name
- **WHEN** `Celeste.exe` has no useful product metadata and its folder agrees with the name or is a generic container or platform folder
- **THEN** its meaningful filename is tried as strong title evidence and the entry remains playable during lookup

#### Scenario: Folder names another game
- **WHEN** `vodka.exe` has no useful product metadata and its folder is `GTA V`, which is meaningful, is not a generic container or platform folder and is unrelated to the name
- **THEN** the program name is not strong evidence, the entry gets suggestions and no automatic match, and the manifest can still confirm the game

#### Scenario: Generic binary name
- **WHEN** a binary is named `Game-Win64-Shipping.exe` and its folder gives no reliable game identity
- **THEN** the name does not cause a speculative automatic match and manual search remains available

### Requirement: Automatic local-evidence matches are conservative
The first DRM-free matching pass SHALL automatically select a unique GameNode identity only when an evidenced external id maps uniquely, or a meaningful evidenced title matches uniquely after conservative normalization. A program name alone without agreeing product, description or manifest evidence SHALL NOT match automatically when the installation folder names another game as described in "Infer a title before asking for a match". It SHALL preserve sequel numbers and edition distinctions. Conflicting signals, ambiguous results, fuzzy-only similarity and incomplete lookup results SHALL remain unmatched suggestions.

#### Scenario: Program name disagrees with its folder
- **WHEN** `vodka.exe` without product metadata is in a folder named `GTA V` and a completed search returns one exact title match for `Vodka`
- **THEN** the entry is not matched automatically, while the same program in a folder named `Vodka` or `Games` is matched automatically

#### Scenario: Manifest external identity
- **WHEN** a strongly identified manifest game has a Steam id that GameNode maps to one game
- **THEN** that identity can match the manual entry without changing its provider, playtime source or launch behavior

#### Scenario: Unique exact title
- **WHEN** executable evidence gives `Celeste` and a completed search returns one exact title match
- **THEN** the entry is matched automatically and its cover is requested

#### Scenario: Edition ambiguity
- **WHEN** the evidence does not distinguish an original game from a remaster, or a sequel from its predecessor
- **THEN** no automatic match is chosen and the user can select a suggested result

#### Scenario: Several exact results or truncated search
- **WHEN** several GameNode identities share the evidenced title or search completeness cannot be established
- **THEN** the application does not select the first returned result automatically

### Requirement: Local matching honors choices and stale-result boundaries
Local-evidence matching SHALL obey existing account-specific chosen-match and no-match overrides. It SHALL retain valid cached matches on lookup failure and ignore results for superseded executable evidence, removed entries or previous accounts. Match provenance and a way to change it SHALL be visible in details.

#### Scenario: Wrong first attempt
- **WHEN** an automatic match is wrong and the user selects another game with Change match
- **THEN** subsequent title inference, rescans and manifest updates retain that choice

#### Scenario: Explicit no-match
- **WHEN** the user marks the entry as having no GameNode game
- **THEN** automatic matching does not resume unless that choice is cleared

#### Scenario: Slow lookup after repair
- **WHEN** an executable is repaired while an earlier lookup is still running
- **THEN** its old result cannot replace the repaired entry's current match

### Requirement: Match suggestions in the detail pane
With a verified session or for a guest, selecting one unmatched or ambiguous entry SHALL search GameNode for its detected title and show up to two suggestions scored by title similarity and release year, each with its confidence. Only suggestions at 40% or more SHALL be shown. Use SHALL match the entry to that game as a chosen match. Entries marked as not a game SHALL NOT get suggestions.

#### Scenario: Suggestions shown
- **WHEN** the user selects an unmatched DRM-free entry detected as "hollow_knight"
- **THEN** the pane lists up to two GameNode games with their covers, years and confidence, the best first

#### Scenario: Use a suggestion
- **WHEN** the user chooses Use on a suggestion
- **THEN** the entry is matched to that game as the user's choice, its cover is downloaded, and later lookups do not replace it

#### Scenario: No good suggestion
- **WHEN** no search result scores 40% or more
- **THEN** no suggestions section is shown and Match stays available

#### Scenario: Offline
- **WHEN** GameNode cannot be reached
- **THEN** no suggestion request is sent and the no-match notice still offers Match

### Requirement: Match search narrows to the declared platform

When a library entry declares a content platform, the match dialog SHALL derive a platform filter
from that record and SHALL show only candidates and search results whose catalog platform
abbreviations intersect it. Entries without a declared platform SHALL keep the current unfiltered
behavior. The search request SHALL remain text-only.

#### Scenario: GameCube entry with mixed search results

- **WHEN** a GameCube entry opens Match and the search returns an NGC game and a Switch game
- **THEN** only the NGC option is visible by default and the dialog shows the GameCube filter

#### Scenario: Entry has no declared platform

- **WHEN** the entry record has no platform field or an unknown platform
- **THEN** no filter is applied and every candidate/result is shown as today

### Requirement: Platform filtering is reversible and explains an empty narrowing

The platform filter SHALL be enabled by default when the platform is known and SHALL expose a
show-all action. When the filter hides every server result, the dialog SHALL distinguish that from
a failed search and keep the search field available. Turning the filter off SHALL restore the full
result list and re-apply the default selection.

#### Scenario: Filter hides every result

- **WHEN** the active platform filter matches none of the server's games
- **THEN** the dialog explains the narrowed-empty state, offers show-all, and keeps the search
  field available

#### Scenario: Show all restores the answer

- **WHEN** the user turns the filter off after it hid results
- **THEN** the complete candidate/result list returns and the default selection is recomputed
  without changing confidence, current-match or confirmation semantics

### Requirement: The details name the origin of a match
For a matched game, the detail pane SHALL say if the match came from the id of the store, from the title
and year, or from a choice.

#### Scenario: Match by the id of the store
- **WHEN** GameNode knows the store id of a game and the user opens its details
- **THEN** the details say that the match came from the id of the store, not from the title

### Requirement: Not a game follows the match actions
Marking an entry as not a game SHALL have the same condition as the match search: a verified session for
a user with an account. When it is not met, the action SHALL be disabled with the reason, so that a user
never makes a choice that cannot be changed back at that moment.

#### Scenario: Offline
- **WHEN** GameNode cannot be reached and the user opens the details of an unmatched game
- **THEN** both Match and Not a game are disabled, with one explanation
