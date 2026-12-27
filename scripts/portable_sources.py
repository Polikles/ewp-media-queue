"""Fetch only locked public inputs. Verify the archive again on every use."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
from urllib.request import urlopen


ROOT = Path(__file__).resolve().parents[1]
CACHE = Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'ytdlp-interface-wsl'
MANIFEST = ROOT / 'packaging/inputs.json'
LOCK = json.loads(MANIFEST.read_text())
DEPS = ROOT / 'ytdlp-interface dependencies.7z'
DEPS_HASH = LOCK['source_archive_sha256']


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def verify(path, expected):
    if path.is_symlink() or not path.is_file() or sha(path) != expected:
        raise ValueError(f'Unverified input: {path.name}')


def obtain(name):
    return obtain_item(name, LOCK['inputs'][name])


def obtain_item(name, item):
    dest = CACHE / 'sources' / item['sha256'] / item['filename']
    if dest.exists():
        verify(dest, item['sha256'])
        return dest
    if os.environ.get('EWP_OFFLINE') == '1':
        raise ValueError(f'Not in offline cache: {name}')
    if not item['url'].startswith('https://'):
        raise ValueError(f'HTTPS required: {name}')
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        staged = Path(tmp) / 'download'
        print(f'Fetching {name} {item["version"]}', flush=True)
        with urlopen(item['url'], timeout=90) as response, staged.open('wb') as output:
            if not response.url.startswith('https://'):
                raise ValueError(f'Insecure redirect: {name}')
            left = item['bytes']
            while chunk := response.read(1024 * 1024):
                left -= len(chunk)
                if left < 0:
                    raise ValueError(f'Oversized input: {name}')
                output.write(chunk)
            if left:
                raise ValueError(f'Short input: {name}')
        verify(staged, item['sha256'])
        staged.replace(dest)
    return dest


def unpack_build_inputs(archiver, deps):
    import subprocess
    import tarfile
    verify(DEPS, DEPS_HASH)
    subprocess.run([archiver, 'x', '-y', f'-o{deps}', DEPS, 'nana', 'libpng', 'libjpeg-turbo-3.1.2'], check=True)
    if (deps / 'bit7z').exists():
        raise ValueError('Refusing to use the historical bit7z tree')
    with tarfile.open(obtain('bit7z')) as archive:
        archive.extractall(deps, filter='data')
    (deps / ('bit7z-' + LOCK['inputs']['bit7z']['commit'])).rename(deps / 'bit7z-4.1.0')
    with tarfile.open(obtain('7zip-source')) as archive:
        archive.extractall(deps / '7zip', filter='data')
