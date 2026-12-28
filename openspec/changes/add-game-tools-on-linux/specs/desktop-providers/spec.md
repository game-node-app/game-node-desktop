# Spec Delta

## ADDED Requirements

### Requirement: A store can say how its launch options take variables
The manifest of a store plugin that comes with the application SHALL be able to give the form of the launch options on Linux in `launch_options`, with `{variables}` at the place of the
variables. The application SHALL refuse the field in a plugin of others, and a value without `{variables}`.

#### Scenario: Steam
- **WHEN** the application shows launch options for a Steam game
- **THEN** the text has `%command%` after the variables, from the manifest of the plugin

#### Scenario: No form
- **WHEN** the manifest has no `launch_options`
- **THEN** only the variable is shown
