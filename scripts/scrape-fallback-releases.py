#!/usr/bin/env python3
"""Generate ports/fallback-releases.toml once (design D18).

The Quiver catalog stays authoritative. Some entries are blocked on Linux because the release
Quiver marks as verified is a Windows-only build, or because Quiver has not ingested the Linux
asset yet. This script reads the current block list, asks Quiver for each project repository and
scrapes GitHub's latest stable release pages (HTML, no API quota) for the newest Linux asset with
a SHA-256. The result is embedded at build time and used only when the verified release has no
installable Linux asset; the user must still accept the unverified build, and a later Quiver
verified release with Linux wins automatically.

This is a manual, one-time (or occasional) regeneration. It does not run in the application.

Usage:
    python3 scripts/scrape-fallback-releases.py [--db PATH] [--doc PATH] [--out PATH]

Prerequisites:
    - A fresh docs/linux-port-blocked.md (regenerate it when the catalog changed).
    - The local GameNode SQLite database with the catalog snapshot.
"""
from __future__ import annotations

import argparse
import datetime
import json
import os
import re
import sqlite3
import tempfile
import time
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_DB = Path.home() / '.local/share/gamenode-desktop/gamenode.sqlite3'
DEFAULT_DOC = ROOT / 'docs/linux-port-blocked.md'
DEFAULT_OUT = ROOT / 'ports/fallback-releases.toml'
UA = 'GameNode-Desktop-fallback-scrape'

SUPPORTED_FORMATS = {
    'appimage', 'zip', '7z', 'bin', 'tar', 'tar.gz', 'tgz', 'tar.xz', 'xz',
    'tar.zst', 'zst', 'tar.bz2', 'bz2', 'deb',
}
SKIP_ASSET_TOKENS = (
    'src', 'source', '-sdk', 'libusb', 'ffmpeg', 'wasm',
    '-debug', '-dbg', '-dev', '-symbols', '-pdb', '-headers',
)


def http_get(url: str, tries: int = 3):
    for attempt in range(tries):
        try:
            request = urllib.request.Request(url, headers={'User-Agent': UA})
            with urllib.request.urlopen(request, timeout=40) as response:
                return response.geturl(), response.read().decode('utf-8', 'replace')
        except Exception:
            if attempt == tries - 1:
                raise
            time.sleep(1.5 * (attempt + 1))


def blocked_ids(doc: Path):
    text = doc.read_text()
    ids = []
    for section in (
        '## No Linux asset in the verified release',
        '## Linux asset in a format the installer cannot use',
        '## No build for this host architecture',
        '## Asset has no usable checksum',
    ):
        chunk = text.split(section, 1)[1].split('\n## ', 1)[0]
        ids += re.findall(r'`(qcat_[0-9a-f-]+)`', chunk)
    return list(dict.fromkeys(ids))


def catalog_snapshot(db: Path):
    connection = sqlite3.connect(db)
    payload = json.loads(
        connection.execute('select payload from port_catalog_snapshot limit 1').fetchone()[0]
    )
    return {entry['catalogId']: entry for entry in payload['entries']}


def infer_os(name: str):
    lower = name.lower()
    if lower.endswith(('.exe', '.msi')) or any(token in lower for token in (
            'windows', 'win32', 'win64', '-win', '_win', 'win-', 'win_')):
        return 'windows'
    if lower.endswith(('.dmg', '.pkg')) or any(token in lower for token in (
            'macos', 'macosx', 'darwin', 'osx', '-mac', '_mac', 'mac-', 'mac_')):
        return 'macos'
    if lower.endswith(('.appimage', '.deb', '.rpm', '.flatpak', '.snap')) or any(
            token in lower for token in (
                'linux', 'lin64', 'lin32', '-lin', '_lin', 'lin-', 'lin_', 'appimage',
                'steamdeck', 'ubuntu', 'debian', 'fedora')):
        return 'linux'
    if lower.endswith(('.tar.gz', '.tgz', '.tar.xz', '.txz', '.tar.zst', '.tzst',
                       '.tar.bz2', '.tbz2', '.tbz', '.tar')):
        return 'linux'
    return None


def infer_architecture(name: str):
    lower = name.lower()
    if any(token in lower for token in ('x86_64', 'x64', 'amd64', 'win64')):
        return 'x86_64'
    if any(token in lower for token in ('aarch64', 'arm64', 'armv8')):
        return 'aarch64'
    if any(token in lower for token in ('armv7', 'armhf', 'arm32')):
        return 'arm'
    if any(token in lower for token in ('i386', 'i686', 'x86')):
        return 'x86'
    return None


def infer_format(name: str):
    lower = name.lower()
    for fmt in ('tar.gz', 'tar.xz', 'tar.zst', 'tar.bz2', 'appimage', 'flatpak', 'deb',
                'rpm', 'snap', '7z', 'zip', 'exe', 'msi', 'dmg', 'pkg', 'tar', 'bin'):
        if lower.endswith('.' + fmt):
            return fmt
    if lower.endswith('.tgz'):
        return 'tgz'
    if lower.endswith('.txz'):
        return 'tar.xz'
    if lower.endswith('.tzst'):
        return 'tar.zst'
    if lower.endswith('.tbz2') or lower.endswith('.tbz'):
        return 'tar.bz2'
    return None


def asset_is_runnable(architecture: str | None):
    # The table is generated for x86_64 Linux, the platform this build runs on. ARM-only releases
    # stay blocked rather than offering a build that cannot start.
    return architecture in (None, '', 'unknown', 'universal', 'any', 'x64', 'x86_64', 'amd64')


def size_bytes(text: str):
    match = re.search(r'([\d.]+)\s*(Bytes|KB|MB|GB)', text)
    if not match:
        return 0
    value = float(match.group(1))
    factor = {'Bytes': 1, 'KB': 1024, 'MB': 1024 ** 2, 'GB': 1024 ** 3}[match.group(2)]
    return int(value * factor) + 1


def release_tags(html: str):
    """Stable tags in the order GitHub lists them (newest first)."""
    tags = []
    for part in html.split('<section id="release-')[1:]:
        match = re.search(r'href="/[^"]+/releases/tag/([^"]+)"', part)
        if not match:
            continue
        if 'Pre-release' in part or '>Draft<' in part:
            continue
        tag = match.group(1)
        if tag not in tags:
            tags.append(tag)
    return tags


def parse_assets(html: str):
    assets = []
    for block in re.split(r'<li[^>]*class="Box-row[^"]*"', html)[1:]:
        link = re.search(r'href="(/[^"]+/releases/download/[^"]+)"', block)
        name = re.search(r'<span class="text-bold">([^<]+)</span>', block)
        digest = re.search(r'sha256:([0-9a-fA-F]{64})', block)
        when = re.search(r'datetime="([^"]+)"', block)
        if not link or not name:
            continue
        filename = name.group(1).strip()
        if filename.endswith(('.sha256', '.sig', '.asc')):
            continue
        if any(token in filename.lower() for token in SKIP_ASSET_TOKENS):
            continue
        assets.append({
            'filename': filename,
            'url': 'https://github.com' + link.group(1),
            'size': size_bytes(block),
            'sha256': digest.group(1).lower() if digest else None,
            'released_at': when.group(1) if when else None,
        })
    return assets


def iso_to_ms(value: str | None):
    if not value:
        return 0
    try:
        moment = datetime.datetime.fromisoformat(value.replace('Z', '+00:00'))
        return int(moment.timestamp() * 1000)
    except ValueError:
        return 0


def select_linux_assets(entry: dict, assets: list[dict]):
    filter_text = ((entry.get('launcher') or {}).get('releaseAssetFilter') or '').lower()
    selected = []
    for asset in assets:
        if infer_os(asset['filename']) != 'linux':
            continue
        fmt = infer_format(asset['filename'])
        if fmt not in SUPPORTED_FORMATS:
            continue
        architecture = infer_architecture(asset['filename'])
        if not asset_is_runnable(architecture):
            continue
        if filter_text and filter_text not in asset['filename'].lower():
            continue
        if not asset['sha256']:
            continue
        selected.append({
            'filename': asset['filename'],
            'url': asset['url'],
            'size': asset['size'],
            'sha256': asset['sha256'],
            'format': fmt,
            'architecture': architecture,
            'released_at': asset['released_at'],
        })
    return selected


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--db', type=Path, default=DEFAULT_DB)
    parser.add_argument('--doc', type=Path, default=DEFAULT_DOC)
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    parser.add_argument(
        '--cache',
        type=Path,
        default=Path(tempfile.gettempdir()) / f'gamenode-fallback-repos-{os.getuid()}.json',
    )
    parser.add_argument('--json', type=Path, default=None, help='also write the raw selection')
    args = parser.parse_args()

    entries = catalog_snapshot(args.db)
    ids = blocked_ids(args.doc)
    print(f'blocked entries: {len(ids)}', flush=True)

    cache = json.loads(args.cache.read_text()) if args.cache.exists() else {}
    repositories = {}
    for index, catalog_id in enumerate(ids, 1):
        entry = entries.get(catalog_id)
        if not entry:
            continue
        if catalog_id in cache:
            repositories[catalog_id] = cache[catalog_id]
            continue
        slug = entry['slug']
        try:
            _, body = http_get('https://api.quiverlauncher.com/api/v1/apps/' + slug)
            repository = (json.loads(body).get('project') or {}).get('repository')
        except Exception as error:
            print(f'detail failed: {slug}: {error}', flush=True)
            repository = None
        if repository:
            repositories[catalog_id] = repository
            cache[catalog_id] = repository
        else:
            print(f'no repository: {slug}', flush=True)
        if index % 20 == 0:
            print(f'details: {index}', flush=True)
        time.sleep(0.15)
    args.cache.write_text(json.dumps(cache, indent=1))

    scraped = {}
    out = []
    for index, (catalog_id, repository) in enumerate(repositories.items(), 1):
        entry = entries[catalog_id]
        if repository not in scraped:
            try:
                _, index_html = http_get(f'https://github.com/{repository}/releases')
                found = (None, [])
                for tag in release_tags(index_html)[:8]:
                    _, assets_html = http_get(
                        f'https://github.com/{repository}/releases/expanded_assets/'
                        + urllib.parse.quote(tag, safe='')
                    )
                    assets = parse_assets(assets_html)
                    if any(infer_os(asset['filename']) == 'linux' for asset in assets):
                        found = (tag, assets)
                        break
                    time.sleep(0.2)
                scraped[repository] = found
            except Exception as error:
                print(f'github failed: {repository}: {error}', flush=True)
                scraped[repository] = (None, [])
            time.sleep(0.35)

        tag, assets = scraped[repository]
        if not tag:
            continue
        linux = select_linux_assets(entry, assets)
        if not linux:
            print(f'no linux asset: {entry["name"]} ({repository}, {tag})', flush=True)
            continue
        out.append({
            'catalogId': catalog_id,
            'name': entry['name'],
            'version': tag,
            'releasedAt': iso_to_ms(linux[0].pop('released_at')),
            'repository': repository,
            'assets': linux,
        })
        print(f'ok: {entry["name"]} -> {tag}', flush=True)

    generated = datetime.date.today().isoformat()
    lines = [
        f'# Generated by scripts/scrape-fallback-releases.py on {generated}. Do not edit by hand.',
        '# One release per catalog entry: the newest stable build with a Linux asset that the',
        "# project published when the table was generated. It is used only when the catalog's",
        '# verified release has no usable Linux asset; the user still has to accept the unverified',
        '# build in the setup. When the catalog verifies a release with a Linux asset, it wins.',
        '',
    ]
    for item in sorted(out, key=lambda value: value['name'].lower()):
        lines.append(f'[entry."{item["catalogId"]}"]')
        lines.append(f'version = {json.dumps(item["version"])}')
        lines.append(f'releasedAt = {item["releasedAt"]}')
        lines.append(f'repository = {json.dumps(item["repository"])}')
        lines.append('assets = [')
        for asset in item['assets']:
            parts = [
                f'filename = {json.dumps(asset["filename"])}',
                f'url = {json.dumps(asset["url"])}',
                f'size = {asset["size"]}',
                f'sha256 = {json.dumps(asset["sha256"])}',
                f'format = {json.dumps(asset["format"])}',
            ]
            if asset['architecture']:
                parts.append(f'architecture = {json.dumps(asset["architecture"])}')
            lines.append('  { ' + ', '.join(parts) + ' },')
        lines.append(']')
        lines.append('')
    args.out.write_text('\n'.join(lines))
    if args.json:
        args.json.write_text(json.dumps(out, indent=1))
    print(f'wrote {args.out} with {len(out)} fallbacks', flush=True)


if __name__ == '__main__':
    main()
