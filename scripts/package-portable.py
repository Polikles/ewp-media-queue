"""Assemble a verified local Windows archive in WSL. No installation or push."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

from portable_evidence import evidence
from portable_release import archiver, prepare, sources
from portable_sources import LOCK, ROOT, sha, verify


def app_files(dist, version):
    plugin = 'queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py'
    files = {'01 - Start EwP Media Queue.exe': dist / '01 - Start EwP Media Queue.exe',
             'LICENSE': ROOT / 'LICENSE', 'ewp-fetch.exe': dist / 'ewp-fetch.exe',
             plugin: dist / plugin}
    files['licenses/Montserrat-OFL.txt'] = ROOT / 'ytdlp-interface/fonts/OFL.txt'
    for name in ('LICENSE-ASSETS.txt', 'CREDITS.txt'):
        files[f'licenses/ewp/{name}'] = ROOT / 'ytdlp-interface/brand' / name
    for guide in ('docs/guide.md', 'docs/pl/guide.md', 'docs/cli.md'):
        files[guide] = ROOT / guide
    for language in ('en', 'pl'):
        for view in ('add', 'batch', 'format'):
            picture = f'docs/images/{language}-{view}.png'
            files[picture] = ROOT / picture
    for name in ('01 - Start EwP Media Queue.exe', 'ewp-fetch.exe'):
        if version.encode('utf-16le') not in files[name].read_bytes():
            raise ValueError(f'Unexpected version in {name}. Run build-wsl.py first.')
    if files[plugin].read_bytes() != (ROOT / plugin).read_bytes():
        raise ValueError('Media plugin changed since the last build. Run build-wsl.py first.')
    return files


def assemble(work, files, mode, target):
    stage = work / 'payload'
    checksums = []
    for name, path in sorted(files.items()):
        if path.is_symlink() or not path.is_file() or not path.stat().st_size:
            raise ValueError(f'Missing or empty input: {name}')
        dest = stage / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, dest)
        if name in LOCK['files']:
            verify(dest, LOCK['files'][name]['sha256'])
        checksums.append(f'{sha(dest)}  {name}\n')
    sums = stage / 'SHA256SUMS'
    sums.write_text(''.join(checksums))
    files['SHA256SUMS'] = sums
    staged = work / target.name
    if mode == 'full':
        subprocess.run([archiver(), 'a', '-tzip', '-mm=Deflate', '-mx=9', '-mmt=5', '-mtc=off',
                        '-bso0', '-bsp0', staged, *files], cwd=stage, check=True)
    else:
        with zipfile.ZipFile(staged, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for name in files:
                archive.write(stage / name, name)
    with zipfile.ZipFile(staged) as archive:
        if sorted(archive.namelist()) != sorted(files):
            raise ValueError('Unexpected ZIP entries')
        for name, path in files.items():
            with archive.open(name) as packed:
                if hashlib.file_digest(packed, 'sha256').hexdigest() != sha(path):
                    raise ValueError(f'Archive verification failed for {name}')
    staged.replace(target)
    print(sha(target), target, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', nargs='?', type=Path, help='Optional local copy of exactly the locked runtime')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--app-7zip', dest='mode', action='store_const', const='app-7zip',
                      help='Build the Windows package for first use and upgrades (default)')
    mode.add_argument('--full', dest='mode', action='store_const', const='full',
                      help='Build a separate internal bundle with the four media executables')
    mode.add_argument('--sources', dest='mode', action='store_const', const='source-materials',
                      help='Collect upstream source materials for redistribution review')
    mode.add_argument('--evidence', type=Path, metavar='FFMPEG_REPORT',
                      help='Assemble supplemental source evidence using a verified FFmpeg report')
    parser.set_defaults(mode='app-7zip')
    args = parser.parse_args()
    if args.evidence:
        args.mode = 'source-evidence'
    if args.mode != 'full' and args.runtime:
        parser.error('A runtime directory is only supported for the full ZIP')
    version = re.search(r'^#define YTDLP_INTERFACE_VERSION "([0-9A-Za-z.-]+)"$',
                        (ROOT / 'ytdlp-interface/version.h').read_text(), re.MULTILINE)
    if not version:
        parser.error('Cannot read the fork version')
    dist = ROOT / 'dist'
    dist.mkdir(exist_ok=True)
    suffix = '-full-portable' if args.mode == 'full' else '-' + args.mode
    target = dist / f'ewp-media-queue-{version[1]}-win64{suffix}.zip'
    try:
        with tempfile.TemporaryDirectory(dir=dist) as temp:
            work = Path(temp)
            if args.mode == 'source-materials':
                files = sources(work)
            elif args.mode == 'source-evidence':
                files = evidence(work, args.evidence)
            else:
                files = app_files(dist, version[1])
                files.update(prepare(work, args.mode, args.runtime))
            assemble(work, files, args.mode, target)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
