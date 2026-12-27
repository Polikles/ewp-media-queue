"""Supplemental source records for the verified Windows tools. Never run downloaded code."""
import hashlib
import json
import re
import struct
import subprocess
import tarfile
import tempfile
import zipfile
from pathlib import Path

from portable_crates import acquire, crate_notices
from portable_python import members
from portable_nested import compare_nested
from portable_release import archiver
from portable_sources import CACHE, LOCK, ROOT, obtain, obtain_item, verify


def digest(body):
    return hashlib.sha256(body).hexdigest()


def sections(body):
    pe = struct.unpack_from('<I', body, 60)[0]
    if body[pe:pe + 4] != b'PE\0\0':
        raise ValueError('Expected Windows executable')
    start = pe + 24 + struct.unpack_from('<H', body, pe + 20)[0]
    result = {}
    for i in range(struct.unpack_from('<H', body, pe + 6)[0]):
        pos = start + i * 40
        name = body[pos:pos + 8].rstrip(b'\0').decode()
        size, offset = struct.unpack_from('<II', body, pos + 16)
        if name in result or offset + size > len(body):
            raise ValueError('Unexpected PE section layout')
        result[name] = digest(body[offset:offset + size])
    return result


def installer_sqlite(path):
    # The embedded Python ZIP has a different SQLite build. Read the installer
    # distributed by actions/python-versions without installing anything.
    with zipfile.ZipFile(path) as archive:
        exe = archive.read('python-3.14.11-amd64.exe')
    start = 903280  # Attached cabinet offset in this pinned WiX bundle.
    size = struct.unpack_from('<I', exe, start + 8)[0]
    if exe[start:start+8] != b'MSCF\0\0\0\0' or start + size > len(exe):
        raise ValueError('Check the attached Python installer cabinet')
    with tempfile.TemporaryDirectory() as work:
        cab = Path(work) / 'payload.cab'
        cab.write_bytes(exe[start:start + size])
        msi = Path(work) / 'library.msi'
        tool = archiver()
        msi.write_bytes(subprocess.check_output([tool, 'x', '-so', cab, 'a6']))
        return subprocess.check_output([tool, 'x', '-so', msi, 'sqlite3.dll'])


def compare_python(paths, refs):
    # The release tag follows the source revision embedded by the build.
    with tarfile.open(obtain('yt-dlp-source')) as src:
        version = src.extractfile('yt-dlp/yt_dlp/version.py').read().decode()
    revision = re.search(r"^RELEASE_GIT_HEAD = '([0-9a-f]{40})'", version, re.M)[1]
    requirements = paths['curl-cffi.txt'].read_text()
    installer = paths['win-x64-pyinstaller.txt'].read_text()
    workflow = paths['build.yml'].read_text()
    for filename in ('build.yml', 'curl-cffi.txt', 'win-x64-pyinstaller.txt'):
        if '/' + revision + '/' not in refs[filename]['url']:
            raise ValueError('Wrong yt-dlp build revision')
    if 'ARCH}-pyinstaller.txt' not in workflow or 'requirements/curl-cffi.txt' not in workflow:
        raise ValueError('Review the x64 dependency selection')
    spdx = json.loads(paths['cpython-windows-spdx'].read_text())
    hashes = {c['checksumValue'] for p in spdx['packages'] for c in p.get('checksums', [])
              if c['algorithm'] == 'SHA256'}
    for key, entry in refs.items():
        if key.startswith('cpython-') and key != 'cpython-windows-spdx':
            if entry['sha256'] not in hashes:
                raise ValueError(f'No Python SPDX checksum for {key}')
        elif key.endswith(('-wheel', '-source')) and key != 'pyinstaller-source':
            text = installer if key == 'pyinstaller-wheel' else requirements
            if '--hash=sha256:' + entry['sha256'] not in text:
                raise ValueError(f'No Windows requirements hash for {key}')

    exe = obtain('yt-dlp').read_bytes()
    bundled, nested = {}, {}
    for name, _, raw in members(exe):
        if name.casefold() in bundled:
            raise ValueError(f'Case-insensitive path collision: {name}')
        bundled[name.casefold()] = digest(raw)
        if name.casefold() in ('base_library.zip', 'pyz.pyz'):
            nested[name.casefold()] = raw
    matches = {}
    for key, path in paths.items():
        if not (key.endswith('-wheel') or key == 'cpython-windows'):
            continue
        with zipfile.ZipFile(path) as archive:
            for name in archive.namelist():
                lower = name.casefold()
                if lower in bundled and digest(archive.read(name)) == bundled[lower]:
                    matches[lower] = key
    if digest(installer_sqlite(paths['actions-python'])) != bundled['sqlite3.dll']:
        raise ValueError('Review the version of SQLite in the Windows build')
    matches['sqlite3.dll'] = 'actions-python'
    with zipfile.ZipFile(paths['pyinstaller-wheel']) as wheel:
        loader = sections(wheel.read('PyInstaller/bootloader/Windows-64bit-intel/run.exe'))
    program = sections(exe)
    differences = sorted(name for name, value in loader.items() if program.get(name) != value)
    if differences != ['.rsrc'] or '.text' not in loader:
        raise ValueError('Recheck PyInstaller bootloader sections')
    unmatched = sorted(k for k in bundled if k.endswith(('.dll', '.pyd')) and k not in matches)
    return dict(executable=digest(exe), build_revision=revision, release_tag_commit=LOCK['inputs']['yt-dlp-source']['commit'],
                matching_members=matches, unmatched_native_members=unmatched,
                nested=compare_nested(nested['pyz.pyz'], nested['base_library.zip'], paths),
                differing_bootloader_sections=differences,
                scope='Case-insensitive paths and exact member bytes. Nested Python paths are compared separately. '
                      'A source hash in requirements alone does not establish linkage.')


def review_deno():
    with zipfile.ZipFile(obtain('deno')) as z:
        binary = z.read(LOCK['files']['deno.exe']['member'])
    if digest(binary) != LOCK['files']['deno.exe']['sha256']:
        raise ValueError('Unexpected Deno executable')
    # Retain package names only. Do not copy paths to the build machine into the report.
    paths = re.findall(rb'\\registry\\src\\[^\\\0]{1,120}\\([^\\\0]{1,150})\\', binary)
    names = {path.decode('ascii') for path in paths if b'~' not in path}
    packages = json.loads(crate_notices()['deno/registry.json'])['packages']
    rows = {}
    for p in packages:
        key = p['name'] + '-' + p['version']
        if key not in names and p['files']:
            continue
        source = 'archive' if p['files'] else 'repository candidate' if p['repository_candidate'] else 'unmatched'
        record = dict(path_marker=key in names, license=p['license'], notice=source)
        if not p['files']:
            # A copyright header helps identify the original author. It is not a full license.
            headers = {}
            with tarfile.open(acquire(p)) as tar:
                for member in tar:
                    if not member.isfile() or not member.name.endswith(('.rs', 'README.md')):
                        continue
                    data = tar.extractfile(member).read(4096).decode('utf-8', 'replace')
                    for line in data.splitlines()[:12]:
                        if 'copyright' in line.lower() and 15 <= len(line) <= 200:
                            headers.setdefault(line.strip(), member.name.split('/', 1)[-1])
            record['header_leads'] = headers
            if 'shared_text' in p:
                record['shared_text'] = p['shared_text']
        rows[key] = record
    if not names or names - rows.keys():
        raise ValueError('Unrecognized Deno registry paths')
    return dict(executable=digest(binary), short_path_count=sum(b'~' in path for path in paths), packages=rows,
                scope='Only packages with a literal path marker or missing archive notices. '
                      'No inference of absence from missing paths. Short paths are not resolved.')


def evidence(work, ffmpeg_report):
    lock = ROOT / 'packaging/python-review.json'
    ffmpeg_lock = ROOT / 'packaging/ffmpeg-cache.json'
    pin = json.loads(ffmpeg_lock.read_text())
    verify(ffmpeg_report, pin['report_sha256'])
    supplement = CACHE / 'ffmpeg-inputs' / pin['sha256'] / 'review'
    for name in ('ffmpeg-secondary.json', 'ffmpeg-notices.txt'):
        verify(supplement / name, pin['supplement'][name])
    for name, value in json.loads(ffmpeg_report.read_text())['binaries'].items():
        if LOCK['files'][name]['sha256'] != value:
            raise ValueError('FFmpeg binaries changed since review')
    refs = json.loads(lock.read_text())
    paths = {key: obtain_item(key, entry) for key, entry in refs.items()}
    files = {'ffmpeg-secondary.json': supplement / 'ffmpeg-secondary.json',
             'ffmpeg-notices.txt': supplement / 'ffmpeg-notices.txt',
             'python-review.json': lock, 'ffmpeg-cache.json': ffmpeg_lock, 'ffmpeg-inventory.json': ffmpeg_report,
             'SCOPE.md': ROOT / 'docs/third-party.md', 'inputs.json': ROOT / 'packaging/inputs.json'}
    for key, path in paths.items():
        if key.endswith('-wheel') or key in ('cpython-windows', 'actions-python'):
            continue  # These binaries are comparison fixtures only.
        group = 'sources/' if key.endswith('-source') or path.name.endswith('.tar.gz') else 'build/'
        if group + path.name in files:
            raise ValueError(f'Duplicate evidence filename {path.name}')
        files[group + path.name] = path
    for name, result in [('yt-dlp-comparison.json', compare_python(paths, refs)), ('deno-review.json', review_deno())]:
        target = work / name
        target.write_text(json.dumps(result, indent=2, sort_keys=True) + '\n')
        files[name] = target
    return files
