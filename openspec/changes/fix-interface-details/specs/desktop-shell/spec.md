# Spec Delta

## ADDED Requirements

### Requirement: Relative times use days
A relative time of 24 hours or more in the status bar and in Settings SHALL be given in whole days, in the
language of the interface.

#### Scenario: Two days
- **WHEN** a store was synced 49 hours ago
- **THEN** the interface says "2 days ago" in English and "há 2 dias" in Portuguese

### Requirement: The sync window tells the truth about the tray
The window that explains the sync SHALL say that the application keeps running after the window closes only
when this is true: on Windows, with a tray icon, and with the preference to close to the tray on.

#### Scenario: Close to the tray is off
- **WHEN** the preference to close to the tray is off and the user opens the window about the sync
- **THEN** the window does not speak of the tray
