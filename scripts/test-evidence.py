"""Verify the separate local evidence bundle without making it a portable runtime input."""
import json
from pathlib import Path
import re
import runpy
import tempfile
import zipfile

from portable_evidence import evidence
from portable_sources import LOCK, ROOT, sha


def main():
    if not __debug__:
        raise RuntimeError('Assertions required')
    version = re.search(r'YTDLP_INTERFACE_VERSION "([^"]+)"', (ROOT / 'ytdlp-interface/version.h').read_text())[1]
    path = ROOT / 'dist' / f'ewp-media-queue-{version}-win64-source-evidence.zip'
    checks = runpy.run_path(str(Path(__file__).with_name('test-portable.py')))
    hashes = checks['inspect'](path)
    assert not any(name.lower().endswith(('.exe', '.dll', '.zip', '.whl')) for name in hashes)
    assert hashes['SCOPE.md'] == sha(ROOT / 'docs/third-party.md')
    assert hashes['python-review.json'] == sha(ROOT / 'packaging/python-review.json')
    with zipfile.ZipFile(path) as z:
        def read(name):
            return json.loads(z.read(name + '.json'))

        sources = read('python-review')
        for key, entry in sources.items():
            if key.endswith('-source') or entry['filename'].endswith('.tar.gz'):
                assert hashes['sources/' + entry['filename']] == entry['sha256']
        ff = read('ffmpeg-inventory')
        assert hashes['ffmpeg-inventory.json'] == read('ffmpeg-cache')['report_sha256']
        assert len(ff['flags']) == 75
        assert sum('checked_by' in r for r in ff['files'].values()) == 127
        assert {k for k, v in ff['files'].items() if 'checked_by' not in v} == set(ff['unreferenced_stages'])
        for name in ('ffmpeg.exe', 'ffprobe.exe'):
            assert ff['binaries'][name] == LOCK['files'][name]['sha256']
        pin = read('ffmpeg-cache')
        assert hashes['ffmpeg-cache.json'] == sha(ROOT / 'packaging/ffmpeg-cache.json')
        for name, value in pin['supplement'].items():
            assert hashes[name] == value
        supplement = read('ffmpeg-secondary')
        assert supplement['cache_sha256'] == pin['sha256']
        assert supplement['inventory_sha256'] == pin['report_sha256']
        stages = supplement['stages']
        assert set(stages) == ff['files'].keys() - set(pin['unreferenced_stages'])
        for name, stage in stages.items():
            assert stage['archive_sha256'] == ff['files'][name]['sha256'] and stage['notices']
        assert len(stages['50-ffnvcodec']['notices']) == 16
        assert stages['99-librsvg']['verified_vendor_files'] == 18678
        assert len(stages['99-librsvg']['cargo_packages']) == 350
        assert len(stages['50-rav1e']['cargo_packages']) == 273
        assert sum(len(s['module_heads']) for s in stages.values()) == 47
        notices = [dict(files=r['notices'], repository_candidate=None) for r in stages.values()]
        checks['check_notices'](notices, z.read('ffmpeg-notices.txt'))
        python = read('yt-dlp-comparison')
        assert python['executable'] == LOCK['files']['yt-dlp.exe']['sha256']
        assert python['matching_members']['sqlite3.dll'] == 'actions-python'
        assert python['matching_members']['python314.dll'] == 'cpython-windows'
        assert python['differing_bootloader_sections'] == ['.rsrc']
        assert len(python['matching_members']) == 91
        nested = python['nested']
        assert len(nested['pyz']) == 1575 and len(nested['base_library']) == 155
        assert all(len(entry['candidates']) == 1 for group in ('pyz', 'base_library')
                   for entry in nested[group].values())
        assert all(entry['candidates'][0]['input'] == 'cpython' for entry in nested['base_library'].values())
        assert nested['pyz']['yt_dlp']['candidates'][0]['input'] == 'yt-dlp-source'
        assert len(python['unmatched_native_members']) == 43
        assert all(n.startswith('api-ms-') or n == 'ucrtbase.dll' for n in python['unmatched_native_members'])
        deno = read('deno-review')
        assert deno['executable'] == LOCK['files']['deno.exe']['sha256']
        assert sum(r['path_marker'] for r in deno['packages'].values()) == 376
        assert deno['packages']['fqdn-0.5.2']['notice'] == 'unmatched'
    with tempfile.TemporaryDirectory() as work:
        wrong = Path(work) / 'wrong-report.json'
        wrong.write_text('{}')
        try:
            evidence(Path(work), wrong)
        except ValueError as exc:
            assert 'Unverified input' in str(exc)
        else:
            raise AssertionError('Accepted unrelated report')
    print('Supplemental source records verified.')


if __name__ == '__main__':
    main()
