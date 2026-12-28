"""Prepare the exact runtime and notices for the portable Windows release."""
import hashlib
import json
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import tempfile
import tarfile
import zipfile

from portable_inventory import review_index
from portable_python import bundle_notices
from portable_crates import crate_notices
from portable_sources import CACHE, DEPS, LOCK, MANIFEST, ROOT, obtain, sha, unpack_build_inputs, verify


def archiver():
    build = runpy.run_path(str(ROOT / 'scripts/build-wsl.py'))
    return build['get_tool'](CACHE, '7zip')


def check_published_sums():
    for key in ('ffmpeg', 'yt-dlp', 'deno'):
        item = LOCK['inputs'][key]
        text = obtain(key + '-checksums').read_text(encoding='utf-8-sig')
        if key == 'deno':
            if not re.search(r'(?im)^Hash\s*:\s*' + item['sha256'] + r'\s*$', text):
                raise ValueError('Deno checksum mismatch')
        elif item['sha256'] + '  ' + item['filename'] not in text.splitlines():
            raise ValueError(f'Checksum mismatch for {key}')


def extract_zip(source, member, dest):
    with zipfile.ZipFile(source) as archive:
        if archive.namelist().count(member) != 1:
            raise ValueError(f'Expected one {member}')
        with archive.open(member) as src, dest.open('wb') as out:
            shutil.copyfileobj(src, out)


def read_tar(source, names):
    # Read only exact regular members, never materialize upstream paths.
    found = {}
    with tarfile.open(source, 'r|*') as tar:
        for member in tar:
            if member.name not in names:
                continue
            if not member.isfile() or member.name in found:
                raise ValueError(f'Invalid source member: {member.name}')
            found[member.name] = tar.extractfile(member).read()
    if found.keys() != names.keys():
        raise ValueError(f'Missing source files in {source.name}: {names.keys() - found.keys()}')
    return {names[k]: value for k, value in found.items()}


def build_notices(deps):
    header = ROOT / 'ytdlp-interface/json.hpp'
    if hashlib.sha256(header.read_bytes().replace(b'\r\n', b'\n')).hexdigest() != LOCK['json_header_sha256']:
        raise ValueError('Recheck the JSON header and license before packaging')
    packages = deps / 'libpng/packages'
    png = (packages / 'libpng.static.1.6.37/build/native/png/png.h').read_bytes()
    end = png.index(b'*/', png.index(b'END OF COPYRIGHT NOTICE')) + 2
    zlib = (packages / 'zlib.static.1.2.5/build/native/include/zlib.h').read_bytes()
    jpeg = deps / 'libjpeg-turbo-3.1.2'
    return {
        '7zip/SDK-license.txt': (deps / '7zip/DOC/License.txt').read_bytes(),
        '7zip/LGPL-2.1.txt': obtain('lgpl').read_bytes(),
        'libraries/bit7z-MPL-2.0.txt': (deps / 'bit7z-4.1.0/LICENSE').read_bytes(),
        'libraries/Nana-Boost-1.0.txt': (deps / 'nana/LICENSE').read_bytes(),
        'libraries/libjpeg-turbo.md': (jpeg / 'LICENSE.md').read_bytes(),
        'libraries/README.ijg': (jpeg / 'README.ijg').read_bytes(),
        'libraries/libpng.txt': png[:end] + b'\n',
        'libraries/zlib.txt': zlib[:zlib.index(b'*/') + 2] + b'\n',
        'libraries/json-MIT.txt': obtain('json-license').read_bytes(),
    }


def runtime_notices():
    notices = read_tar(obtain('yt-dlp-source'), {'yt-dlp/LICENSE': 'yt-dlp/UNLICENSE.txt'})
    notices['yt-dlp/THIRD_PARTY_LICENSES.txt'] = obtain('yt-dlp-notices').read_bytes()
    notices.update(bundle_notices())
    notices.update(crate_notices())
    notices.update(read_tar(obtain('cpython'), {'Python-' + LOCK['inputs']['cpython']['version'] + '/LICENSE':
                                               'yt-dlp/CPython-LICENSE.txt'}))
    notices.update(read_tar(obtain('deno-source'), {
        'deno/LICENSE.md': 'deno/LICENSE.md',
        'deno/cli/tsc/dts/node/LICENSE': 'deno/node-types.txt',
        'deno/cli/tsc/dts/node/undici/LICENSE': 'deno/undici.txt',
        'deno/ext/webgpu/LICENSE.md': 'deno/webgpu.md',
    }))
    for key in ('typescript', 'typescript-notices', 'v8', 'v8-main', 'v8-fdlibm', 'v8-strongtalk', 'rusty-v8'):
        notices['deno/' + key + '.txt'] = obtain(key).read_bytes()
    prefix = Path(LOCK['files']['ffmpeg.exe']['member']).parents[1]
    with zipfile.ZipFile(obtain('ffmpeg')) as archive:
        notices['GPL-3.0.txt'] = archive.read((prefix / 'LICENSE.txt').as_posix())
    notices['ffmpeg/build.txt'] = (ROOT / 'packaging/ffmpeg-build.txt').read_bytes()
    commit = LOCK['inputs']['ffmpeg-source']['version']
    notices.update(read_tar(obtain('ffmpeg-source'), {
        'FFmpeg-' + commit + '/LICENSE.md': 'ffmpeg/LICENSE.md',
    }))
    return notices


def prepare(work, mode, supplied=None):
    """Return only explicit archive entries from verified local and upstream inputs."""
    tool = archiver()
    # Keep thousands of SDK and source files on the native WSL filesystem.
    with tempfile.TemporaryDirectory(dir=CACHE) as scratch:
        deps = Path(scratch) / 'deps'
        unpack_build_inputs(tool, deps)
        notices = build_notices(deps)
    files = {'THIRD-PARTY.txt': ROOT / 'packaging/THIRD-PARTY.txt'}
    full = mode == 'full'
    if mode not in ('app-7zip', 'full'):
        raise ValueError(f'Unsupported application package: {mode}')
    # Preserve the exact archives for bit7z and the 7-Zip DLL and headers.
    source_keys = ('bit7z', '7zip-source')
    for key in source_keys:
        archive = obtain(key)
        files['licenses/sources/' + archive.name] = archive
    keys = [*source_keys, 'json-license', 'lgpl', '7zip']
    target = work / 'runtime'
    target.mkdir()
    # Read the official installer as a container without running it.
    subprocess.run([tool, 'x', '-y', '-bso0', '-bsp0', f'-o{target}',
                    obtain('7zip'), '7z.dll', 'License.txt'], check=True)
    notices['7zip/License.txt'] = (target / 'License.txt').read_bytes()
    tools = {'7z.dll': LOCK['files']['7z.dll']}
    if full:
        files['MEDIA-TOOLS.txt'] = ROOT / 'packaging/MEDIA-TOOLS.txt'
        check_published_sums()
        notices.update(runtime_notices())
        keys = sorted(LOCK['inputs'])
        tools = LOCK['files']
    for name, record in tools.items():
        local = target / name
        if supplied:
            # Even a manually provided runtime must match the reviewed binaries.
            local = supplied / name
        elif name != '7z.dll':
            source = obtain(record['input'])
            if record['member'] is None:
                shutil.copyfile(source, local)
            else:
                extract_zip(source, record['member'], local)
        verify(local, record['sha256'])
        files[name] = local
    # A release-specific inventory does not imply anything about tools kept by an overlay.
    summary = dict(LOCK, package=mode, files=tools,
                   inputs={key: LOCK['inputs'][key] for key in sorted(keys)})
    notices[f'PROVENANCE-{mode}.json'] = (json.dumps(summary, indent=2) + '\n').encode()
    for name, content in notices.items():
        file = work / 'licenses' / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(content)
        files['licenses/' + name] = file
    return files


def sources(work):
    files = {'inputs.json': MANIFEST, 'ffmpeg-build.txt': ROOT / 'packaging/ffmpeg-build.txt', 'THIRD-PARTY.txt': ROOT / 'packaging/THIRD-PARTY.txt',
             'SCOPE.md': ROOT / 'docs/third-party.md'}
    files['MEDIA-TOOLS.txt'] = ROOT / 'packaging/MEDIA-TOOLS.txt'
    files['dependency-review.json'] = review_index(work)
    files['ffmpeg-cache.json'] = ROOT / 'packaging/ffmpeg-cache.json'
    files['build/verify-ffmpeg-cache.py'] = ROOT / 'scripts/verify-ffmpeg-cache.py'
    files['build/ffmpeg_secondary.py'] = ROOT / 'scripts/ffmpeg_secondary.py'
    files['crate-repositories.json'] = ROOT / 'packaging/crate-repositories.json'
    for name, body in (bundle_notices() | crate_notices()).items():
        target = work / 'notices' / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(body)
        files['notices/' + name] = target
    for script in ('build-wsl.py', 'ui_icons.py', 'portable_sources.py', 'portable_inventory.py', 'portable_python.py', 'portable_crates.py'):
        files['build/' + script] = ROOT / 'scripts' / script
    for key in ('bit7z', '7zip-source', 'cpython', 'websockets', 'curl-cffi', 'yt-dlp-source', 'yt-dlp-notices', 'deno-source', 'ffmpeg-source',
                'ffmpeg-build', 'ffmpeg-checksums', 'deno-checksums', 'yt-dlp-checksums'):
        p = obtain(key)
        files[key + '/' + p.name] = p
    for key in ('v8', 'v8-main', 'v8-fdlibm', 'v8-strongtalk', 'rusty-v8',
                'typescript', 'typescript-notices', 'json-license', 'lgpl'):
        files['notices/' + obtain(key).name] = obtain(key)
    files['build/LICENSE'] = ROOT / 'LICENSE'
    files['upstream/json.hpp'] = ROOT / 'ytdlp-interface/json.hpp'
    for patch in sorted((ROOT / 'scripts').glob('nana-*.patch')):
        files['build/' + patch.name] = patch
    for name in ('queue_font.hpp', 'control_marks.hpp', 'ui_language.hpp'):
        files['build/' + name] = ROOT / 'ytdlp-interface' / name
    # Retain licenses along with each source snapshot.
    verify(DEPS, LOCK['source_archive_sha256'])
    files['upstream/' + DEPS.name] = DEPS
    return files
