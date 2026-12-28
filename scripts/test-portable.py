"""Check the App + 7-Zip release. Optionally compare internal full and source archives."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile

from portable_sources import DEPS, LOCK, ROOT, sha


def inspect(path):
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        assert len(set(names)) == len(names)
        for name in names:
            assert not name.startswith('/') and '\\' not in name and ':' not in name
            assert not set(name.split('/')) & {'', '.', '..', 'unfinished_qitems', '.git'}
            assert not name.endswith(('.ewpq', '.part', '.ytdl', '.pdb', 'debug_log.txt', 'cookies.txt'))
        expected = {}
        for line in archive.read('SHA256SUMS').decode().splitlines():
            digest, name = line.split('  ', 1)
            assert name not in expected
            expected[name] = digest
        assert set(names) == set(expected) | {'SHA256SUMS'}
        for name, digest in expected.items():
            with archive.open(name) as packed:
                assert hashlib.file_digest(packed, 'sha256').hexdigest() == digest, name
        print(path.name, path.stat().st_size, sha(path), len(names), 'entries', flush=True)
        return expected


def check_notices(packages, data):
    expected = {value for row in packages for value in row['files'].values()}
    expected.update(row['repository_candidate']['sha256'] for row in packages if row['repository_candidate'])
    seen = set()
    offset = data.index(b'\n') + 1
    while offset < len(data):
        match = re.compile(rb'\n===== SHA-256 ([0-9a-f]{64}) \(([0-9]+) bytes\) =====\n').match(data, offset)
        assert match
        digest = match[1].decode()
        end = match.end() + int(match[2])
        assert hashlib.sha256(data[match.end():end]).hexdigest() == digest
        assert data[end:end + 1] == b'\n' and digest not in seen
        seen.add(digest)
        offset = end + 1
    assert seen == expected and seen
    for row in packages:
        if row.get('shared_text'):
            assert not row['files'] and not row['repository_candidate']
            assert row['shared_text']['sha256'] in seen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--full', action='store_true', help='Also verify the internal full and source materials ZIPs')
    args = parser.parse_args()
    if not __debug__:
        raise RuntimeError('Assertions required')
    version = re.search(r'YTDLP_INTERFACE_VERSION "([^"]+)"', (ROOT / 'ytdlp-interface/version.h').read_text())[1]
    dist = ROOT / 'dist'
    stem = f'ewp-media-queue-{version}-win64'
    runtime = set(LOCK['files'])
    apps = {'01 - Start EwP Media Queue.exe', 'ewp-fetch.exe'}
    common = {}
    modes = [('app-7zip', {'7z.dll'})]
    if args.full:
        modes.append(('full', runtime))
    for mode, tools in modes:
        path = dist / (stem + ('-full-portable' if mode == 'full' else '-' + mode) + '.zip')
        hashes = inspect(path)
        assert {k for k in hashes if k.lower().endswith(('.dll', '.exe'))} == apps | tools
        expected_sources = {'licenses/sources/' + LOCK['inputs'][key]['filename']: LOCK['inputs'][key]['sha256']
                            for key in ('bit7z', '7zip-source')}
        assert {k: v for k, v in hashes.items() if k.startswith('licenses/sources/')} == expected_sources
        record = f'licenses/PROVENANCE-{mode}.json'
        records = {record}
        if mode == 'full':
            records.update({'licenses/yt-dlp/bundle.json', 'licenses/deno/registry.json',
                            'licenses/deno/workspace.json'})
        assert {k for k in hashes if k.endswith('.json')} == records
        with zipfile.ZipFile(path) as archive:
            inventory = json.loads(archive.read(record))
            assert inventory['files'] == {n: LOCK['files'][n] for n in tools}
            assert inventory['package'] == mode
            if mode != 'full':
                assert set(inventory['inputs']) == {'bit7z', '7zip-source', 'json-license', 'lgpl', '7zip'}
                public = apps | tools | set(expected_sources) | {
                    'LICENSE', 'THIRD-PARTY.txt', record, 'licenses/Montserrat-OFL.txt',
                    'licenses/ewp/CREDITS.txt', 'licenses/ewp/LICENSE-ASSETS.txt',
                    'licenses/7zip/License.txt', 'licenses/7zip/SDK-license.txt', 'licenses/7zip/LGPL-2.1.txt',
                    'queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py',
                    'docs/guide.md', 'docs/pl/guide.md', 'docs/cli.md',
                }
                public.update('licenses/libraries/' + n for n in (
                    'bit7z-MPL-2.0.txt', 'Nana-Boost-1.0.txt', 'libjpeg-turbo.md', 'README.ijg',
                    'libpng.txt', 'zlib.txt', 'json-MIT.txt'))
                public.update(f'docs/images/{lang}-{view}.png' for lang in ('en', 'pl')
                              for view in ('add', 'batch', 'format'))
                assert set(hashes) == public, set(hashes) ^ public
                for guide in ('docs/guide.md', 'docs/pl/guide.md'):
                    text = archive.read(guide).decode()
                    assert path.name in text and 'app-only' not in text
                    assert all(label in text for label in ('Update yt-dlp', 'Update FFmpeg', 'Update Deno'))
                assert hashes['THIRD-PARTY.txt'] == sha(ROOT / 'packaging/THIRD-PARTY.txt')
            for key, value in inventory['inputs'].items():
                assert value == LOCK['inputs'][key]
            assert b'Mozilla Public License' in archive.read('licenses/libraries/bit7z-MPL-2.0.txt')
            assert b'Independent JPEG Group' in archive.read('THIRD-PARTY.txt')
            if tools:
                assert b'unRAR' in archive.read('licenses/7zip/License.txt')
            if mode == 'full':
                assert inventory['inputs'] == LOCK['inputs']
                bundle = json.loads(archive.read('licenses/yt-dlp/bundle.json'))
                assert bundle['executable'] == hashes['yt-dlp.exe']
                members = bundle['members']
                assert members['python314.dll']['product_version'] == LOCK['inputs']['cpython']['version']
                assert 'VCRUNTIME140.dll' in members and 'ucrtbase.dll' in members
                for mod, key in [('curl_cffi', 'curl-cffi'), ('websockets', 'websockets')]:
                    entry = f"{mod}-{LOCK['inputs'][key]['version']}.dist-info/licenses/LICENSE"
                    assert members[entry]['sha256'] == hashes[f'licenses/yt-dlp/{key}-LICENSE.txt']
                assert b'PYTHON SOFTWARE FOUNDATION' in archive.read('licenses/yt-dlp/CPython-LICENSE.txt')
                assert b'GENERAL PUBLIC LICENSE' in archive.read('licenses/GPL-3.0.txt')
                assert b'Python | PSF' in archive.read('licenses/yt-dlp/THIRD_PARTY_LICENSES.txt')
                assert b'MIT License' in archive.read('licenses/deno/LICENSE.md')
                rust = json.loads(archive.read('licenses/deno/registry.json'))
                assert rust['deno_source'] == LOCK['inputs']['deno-source']['sha256']
                check_notices(rust['packages'], archive.read('licenses/deno/registry-notices.txt'))
                assert sum(bool(p.get('shared_text')) for p in rust['packages']) == 38
                assert [p['license'] for p in rust['packages'] if 'shared_text' in p and not p['shared_text']] == ['MIT'] * 11
                workspace = json.loads(archive.read('licenses/deno/workspace.json'))
                assert workspace['deno_source'] == rust['deno_source']
                assert len(workspace['packages']) == 81
                assert sum(p['license'] == 'MIT' for p in workspace['packages'].values()) == 79
                assert b'--enable-gpl' in archive.read('licenses/ffmpeg/build.txt')
        for tool in tools:
            assert hashes[tool] == LOCK['files'][tool]['sha256']
        for name in apps:
            assert hashes[name] == sha(dist / name)
        for name in hashes:
            if name.startswith(('docs/', 'queue-tools/')):
                assert hashes[name] == sha(ROOT / name)
        for name, digest in common.items():
            assert hashes[name] == digest, name
        if mode == 'app-7zip':
            common = {k: v for k, v in hashes.items() if k != record}

    if not args.full:
        print('App + 7-Zip release contents, sources and notices passed.')
        return
    material = inspect(dist / (stem + '-source-materials.zip'))
    with zipfile.ZipFile(dist / (stem + '-source-materials.zip')) as archive:
        index = json.loads(archive.read('dependency-review.json'))
        cache = json.loads(archive.read('ffmpeg-cache.json'))
        assert cache['recipe'] == LOCK['inputs']['ffmpeg-build']['version']
        assert material['ffmpeg-cache.json'] == sha(ROOT / 'packaging/ffmpeg-cache.json')
        for key, digest in index['inputs'].items():
            assert digest == LOCK['inputs'][key]['sha256']
        assert any(p['name'] == 'Python' and p['license'] == 'PSF-2.0' for p in index['yt-dlp'])
        assert any(p['name'] == 'v8' and len(p['sha256']) == 64 for p in index['deno'])
        assert sorted((p['name'], p['version'], p['sha256']) for p in index['deno'] if 'url' in p) == sorted(
            (p['name'], p['version'], p['sha256']) for p in rust['packages'])
        local = {p['name'] + '-' + p['version'] for p in index['deno'] if p['source'].startswith('local path')}
        assert local == workspace['packages'].keys()
        for name in ('registry.json', 'registry-notices.txt', 'workspace.json'):
            assert material['notices/deno/' + name] == hashes['licenses/deno/' + name]
        assert 'libx264' in index['ffmpeg']['enabled']
        assert any(p['script'].endswith('-x264.sh') and p['revision'] for p in index['ffmpeg']['recipes'])
    assert material['notices/yt-dlp/bundle.json'] == hashes['licenses/yt-dlp/bundle.json']
    assert material['upstream/' + DEPS.name] == LOCK['source_archive_sha256']
    assert material['inputs.json'] == sha(ROOT / 'packaging/inputs.json')
    for script in ('ui_icons.py', 'build-wsl.py', 'portable_sources.py'):
        assert material['build/' + script] == sha(ROOT / 'scripts' / script)
    for key in ('7zip-source', 'bit7z', 'cpython', 'curl-cffi', 'websockets', 'ffmpeg-source', 'ffmpeg-build', 'deno-source', 'yt-dlp-source'):
        item = LOCK['inputs'][key]
        assert material[key + '/' + item['filename']] == item['sha256']
    print('Checksums, notices, runtime, application packages and source inputs passed.')


if __name__ == '__main__':
    main()
