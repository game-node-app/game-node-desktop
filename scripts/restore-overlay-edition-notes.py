#!/usr/bin/env python3
"""Restore the README-derived edition notes in ports/overlay.toml.

The 2026-11-29 sweep that matched project READMEs to the catalog is recorded in
docs/linux-port-edition-notes.md. The exact notes are also kept in
scripts/data/edition-notes.json so this file can be restored without scraping 1000 READMEs again.

The script never removes an entry or another field: it replaces/creates the `edition` key for the
recorded catalog ids. Run it when an overlay refresh, a bad merge or a manual edit dropped the
notes:

    python3 scripts/restore-overlay-edition-notes.py
    python3 scripts/restore-overlay-edition-notes.py --overlay /tmp/overlay.toml

The fallback release table has its own generator: scripts/scrape-fallback-releases.py.
"""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_NOTES = ROOT / 'scripts/data/edition-notes.json'
DEFAULT_OVERLAY = ROOT / 'ports/overlay.toml'


def section_pattern(catalog_id: str) -> re.Pattern[str]:
    return re.compile(
        r'(?ms)^\[entry\."' + re.escape(catalog_id) + r'"\]\n(.*?)(?=^\[|\Z)'
    )


def restore(overlay: str, notes: list[dict]) -> tuple[str, int, int]:
    replaced = 0
    appended = 0
    for note in notes:
        catalog_id = note['catalogId']
        edition = note['edition']
        line = f'edition = {json.dumps(edition, ensure_ascii=False)}'
        match = section_pattern(catalog_id).search(overlay)
        if match:
            body = match.group(1)
            if re.search(r'(?m)^edition\s*=', body):
                body = re.sub(r'(?m)^edition\s*=.*$', line, body, count=1)
            else:
                body = body.rstrip('\n') + '\n' + line + '\n'
            overlay = overlay[: match.start(1)] + body + overlay[match.end(1) :]
            replaced += 1
        else:
            overlay = overlay.rstrip('\n') + (
                f'\n\n[entry."{catalog_id}"]\n{line}\n'
            )
            appended += 1
    return overlay, replaced, appended


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--notes', type=Path, default=DEFAULT_NOTES)
    parser.add_argument('--overlay', type=Path, default=DEFAULT_OVERLAY)
    parser.add_argument('--check', action='store_true', help='report what would change')
    args = parser.parse_args()

    notes = json.loads(args.notes.read_text())
    before = args.overlay.read_text()
    after, replaced, appended = restore(before, notes)
    if args.check:
        print(
            f'{len(notes)} notes: {replaced} sections updated, '
            f'{appended} sections added; overlay unchanged ({len(before)} bytes)'
        )
        return
    args.overlay.write_text(after)
    print(
        f'{len(notes)} notes: {replaced} sections updated, '
        f'{appended} sections added; wrote {args.overlay}'
    )


if __name__ == '__main__':
    main()
