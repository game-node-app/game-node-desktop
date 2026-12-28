# Spec Delta

## ADDED Requirements

### Requirement: Copies that another program owns
A copy that the app cannot replace, such as one from a .deb or a .rpm, SHALL still look for new versions. It SHALL NOT download or
install one. Settings SHALL say that this copy cannot update itself, and SHALL offer the download page of its channel.

#### Scenario: New version for a package
- **WHEN** the app from a .deb or a .rpm finds a newer version
- **THEN** it shows the version with a button for the download page, and changes no file in `/opt/gamenode`
