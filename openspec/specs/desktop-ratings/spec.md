# desktop-ratings Specification

## Purpose

Let the user see and set their GameNode rating of a game in the app, and never lose the text of a review that
they wrote on GameNode.

## Requirements

### Requirement: Rating in the details
The details of one matched game SHALL show the user's rating on GameNode in stars, in steps of half a star, or
that there is none. A click on a star SHALL save the rating. The app SHALL say that the rating is public.

#### Scenario: Set a rating
- **WHEN** the user clicks the fourth star of a game without a rating
- **THEN** 4 / 5 shows at once and goes to GameNode

#### Scenario: Half a star
- **WHEN** the user clicks the same star again
- **THEN** the rating becomes half a star less

### Requirement: The text of a review stays
Before the app saves a rating, it SHALL read the user's review on GameNode, and SHALL send its text back as it was
with the new rating. When the review cannot be read, the app SHALL write nothing and SHALL keep the rating for later.

#### Scenario: Review with a text
- **WHEN** the user has a review with a text and 3.5 stars, and sets 4.5 stars in the app
- **THEN** GameNode has 4.5 stars and the same text

#### Scenario: Review cannot be read
- **WHEN** GameNode does not answer the question about the review
- **THEN** the rating is not sent, and it waits on this computer

### Requirement: No way to remove a rating
The app SHALL NOT offer to remove a rating, because that would remove the whole review. It SHALL NOT send zero
stars.

#### Scenario: Zero stars
- **WHEN** a rating of zero is asked for
- **THEN** nothing is sent

### Requirement: The last choice counts
While one rating is on its way, the app SHALL keep only the newest later choice and SHALL send it after the first.
It SHALL ignore an answer that is older than the choice of the user.

#### Scenario: Three fast clicks
- **WHEN** the user sets 5, 4.5 and 2 stars one after the other
- **THEN** 2 stars show at once, and GameNode has 2 stars at the end

### Requirement: A rating that was not saved
When GameNode refuses a rating, the app SHALL show the old value and SHALL say which rating was not saved. It SHALL
offer to try again and to dismiss it. When GameNode cannot be reached, the rating SHALL stay and wait, as
`desktop-offline` says. When the details of the game are not in view, a message SHALL tell either result.

#### Scenario: Refused
- **WHEN** GameNode refuses a rating
- **THEN** the details show the old value and the rating that was not saved, with Try again and Dismiss

#### Scenario: Offline
- **WHEN** GameNode cannot be reached while a rating is sent
- **THEN** the details show the new rating, say that it waits, and offer to take it back

### Requirement: When a rating cannot be set
Without an account, or for a game without a match, the details SHALL say why there is no rating to set.
When the present rating cannot be read while GameNode answers, they SHALL say so and offer to try again. Offline, the
user SHALL be able to rate a known library game without its present rating.

#### Scenario: No account
- **WHEN** nobody is signed in
- **THEN** the details say that the rating needs an account, and no stars can be clicked

### Requirement: Few questions
The app SHALL ask for a rating only when the details of a game in the user's GameNode library stay open for some
seconds, or when a recap opens. It SHALL NOT ask again for ten minutes after an answer.

#### Scenario: Walk through the library
- **WHEN** the user goes through many games with the arrow keys
- **THEN** only the game where the user stops is asked about

### Requirement: One rating everywhere
The details and the recap SHALL show the same rating. The ratings SHALL belong to the account that is open.

#### Scenario: Rating from the recap
- **WHEN** the user saves 2.5 stars in the recap
- **THEN** the details of the game show 2.5 stars

#### Scenario: Another account
- **WHEN** the user signs out
- **THEN** the ratings of that account do not show any more
