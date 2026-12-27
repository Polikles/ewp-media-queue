"""Assemble a local Windows test archive from a WSL build and a portable runtime."""

import argparse
import hashlib
from pathlib import Path
import re
import tempfile
import zipfile


REPO = Path(__file__).resolve().parents[1]
TOOLS = ('yt-dlp.exe', 'ffmpeg.exe', 'ffprobe.exe', 'deno.exe', '7z.dll')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', nargs='?', type=Path, help='Directory containing the five portable runtime files')
    parser.add_argument('--app-only', action='store_true', help='Upgrade a portable copy without replacing its installed tools')
    args = parser.parse_args()
    if args.app_only == bool(args.runtime):
        parser.error('Choose either a runtime directory or --app-only')
    version = re.search(r'^#define YTDLP_INTERFACE_VERSION "([0-9A-Za-z.-]+)"$',
                        (REPO / 'ytdlp-interface/version.h').read_text(), re.MULTILINE)
    if not version:
        parser.error('Cannot read the fork version')
    dist = REPO / 'dist'
    suffix = '-app-only' if args.app_only else ''
    target = dist / f'ewp-media-queue-{version[1]}-win64{suffix}.zip'
    # Never include settings, queue records, caches, or media from the test directory.
    plugin = 'queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py'
    files = {'01 - Start EwP Media Queue.exe': dist / '01 - Start EwP Media Queue.exe', 'LICENSE': REPO / 'LICENSE',
             'ewp-fetch.exe': dist / 'ewp-fetch.exe',
             plugin: dist / plugin}
    if not args.app_only:
        files.update({name: args.runtime / name for name in TOOLS})
    files['licenses/Montserrat-OFL.txt'] = REPO / 'ytdlp-interface/fonts/OFL.txt'
    for name in ('LICENSE-ASSETS.txt', 'CREDITS.txt'):
        files[f'licenses/ewp/{name}'] = REPO / 'ytdlp-interface/brand' / name
    for guide in ('docs/guide.md', 'docs/pl/guide.md', 'docs/cli.md'):
        files[guide] = REPO / guide
    for language in ('en', 'pl'):
        for view in ('add', 'batch', 'format'):
            picture = f'docs/images/{language}-{view}.png'
            files[picture] = REPO / picture
    for path in files.values():
        if not path.is_file() or not path.stat().st_size:
            parser.error(f'Missing or empty input {path}')
    if files[plugin].read_bytes() != (REPO / plugin).read_bytes():
        parser.error('Media plugin changed since the last build. Run build-wsl.py first.')
    with tempfile.TemporaryDirectory(dir=dist) as work:
        staged = Path(work) / target.name
        with zipfile.ZipFile(staged, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=3) as archive:
            for name, path in files.items():
                archive.write(path, name)
        with zipfile.ZipFile(staged) as archive:
            if archive.testzip() is not None or archive.namelist() != list(files):
                parser.error('Archive verification failed')
        staged.replace(target)
    with target.open('rb') as stream:
        print(hashlib.file_digest(stream, 'sha256').hexdigest(), target)


if __name__ == '__main__':
    main()
