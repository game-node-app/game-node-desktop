# Design

- `DetailView.prefix` has the path, or "" for a game without a prefix. The engine fills it without disk work, so it can name a folder that is not there yet.
- The screens send the present command `OpenPrefix` with the key of the game. The engine finds the path itself.
- A DRM-free game uses the present job, which makes a missing folder. A store game has a job of its own: the worker accepts only a full path to a folder with `drive_c`, the same rule as for saves, because the value comes from a plugin.
