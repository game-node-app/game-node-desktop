# Spec Delta

## ADDED Requirements

### Requirement: Offer Insights once
Home SHALL offer Insights in one quiet card when the sessions of this computer are enough for the gaming fingerprint: ten hours on 14 days in the last 12 months, without hidden games. The card SHALL go away for good when the user closes it or opens Insights in any way, also after a restart. It SHALL wait while Home offers the summary of a month or a year. The card SHALL show no result.

#### Scenario: Enough play
- **WHEN** the sessions reach ten hours on 14 days and the user never opened Insights
- **THEN** Home shows the card, and its button opens Insights

#### Scenario: Close the card
- **WHEN** the user closes the card and starts the app again
- **THEN** the card does not come back

#### Scenario: Opened from the sidebar
- **WHEN** the user opens Insights from the sidebar before the card shows
- **THEN** Home never shows the card

#### Scenario: Summary of the month
- **WHEN** the summary of the last month is ready too
- **THEN** only the card of the summary shows

## MODIFIED Requirements

### Requirement: The last seven days
Home SHALL show the play time of each of the last seven days as bars, with today last, and their sum. It
SHALL count the sessions that this computer saw. A session over midnight SHALL count for both days.
Hidden games and sessions under one minute SHALL be left out. The card SHALL lead to the summary of the
month and to Insights.

#### Scenario: Session over midnight
- **WHEN** a session began at 23:00 yesterday and ended at 01:00 today
- **THEN** yesterday and today each get one hour of it

#### Scenario: No session
- **WHEN** this computer has no session of a visible game
- **THEN** Home shows no card for the week
