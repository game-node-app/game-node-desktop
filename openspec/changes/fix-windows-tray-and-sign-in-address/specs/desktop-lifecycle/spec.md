# Spec Delta

## ADDED Requirements

### Requirement: The tray follows the taskbar
When Windows makes its taskbar after the application started, or makes it again, the application SHALL
add its tray icon and SHALL then treat the tray as available. Close to the tray and the start options in
Settings SHALL follow this state without a restart. The change alone SHALL NOT show or hide the window.

#### Scenario: The app starts before the taskbar
- **WHEN** the application starts with Windows before the taskbar is ready, and the taskbar comes later
- **THEN** the tray icon appears, and closing the window keeps the application in the tray when the user
  chose that

#### Scenario: Explorer starts again
- **WHEN** Explorer ends and starts again while the application is in the tray
- **THEN** the icon and its menu are there again and the application keeps running
