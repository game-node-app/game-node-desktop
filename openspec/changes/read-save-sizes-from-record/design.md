# Design

## Context

Ludusavi 0.31.0 keeps `mapping.yaml` in the folder of a game. `restore --preview` reports in `overall.totalBytes` the sum of the `size` fields of the selected copy in that file. It does not measure the copied files, so a damaged or missing file does not change the number. `backups` returns the folder as `backupPath`.

## Decisions

### D1. Read the record, do not measure the folders

The files on the disk can give another number than the plan: the export of the registry is a file, and a damaged copy has other sizes. The record is the source of the present number.

### D2. A strict reader that gives up

The reader knows only the layout that Ludusavi writes for whole copies, which are the only ones that the app makes. An unknown line gives no size for any copy. These copies are asked from the restore plan:

| Copy | Reason |
| --- | --- |
| Without files | It may hold only registry keys, and the plan reads these from another file |
| With copies of differences in the record | The size depends on two entries |
| With a path that has escapes, a network place, `//`, `.`, `..`, a placeholder or an unusual end | Ludusavi could read two such paths as one place |
| With paths that are not sorted or are there twice | Ludusavi did not write them |

*Alternative considered:* a complete YAML library and the path rules of Ludusavi. This is more code that must follow Ludusavi exactly, for rare names.

### D3. One version check for one helper file

Before each question of a history request, the worker compares the file facts of the helper (identity, size, times) with those from before the last version check. The version is checked again when they differ, when the helper is a link, or when the facts cannot be read. The time between a check and the start of the program existed before. The result is not kept after the request.

## Risks

- **A later Ludusavi can change the record or the plan.** The version is pinned, and a test with the real program compares both numbers. Set `GN_TEST_LUDUSAVI` and run it when the version changes.
- **Registry saves on Windows** were read in the source of Ludusavi, not run. Copies with files and registry keys use the record, because the plan counts only the files.
