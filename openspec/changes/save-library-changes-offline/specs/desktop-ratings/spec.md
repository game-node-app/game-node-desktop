# Spec Delta

## MODIFIED Requirements

### Requirement: The text of a review stays
Before the app saves a rating, it SHALL read the user's review on GameNode, and SHALL send its text back as it was
with the new rating. When the review cannot be read, the app SHALL write nothing and SHALL keep the rating for later.

#### Scenario: Review with a text
- **WHEN** the user has a review with a text and 3.5 stars, and sets 4.5 stars in the app
- **THEN** GameNode has 4.5 stars and the same text

#### Scenario: Review cannot be read
- **WHEN** GameNode does not answer the question about the review
- **THEN** the rating is not sent, and it waits on this computer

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
