"""Index upstream declarations for review. No upstream scripts are executed."""
import json
import re
import tarfile
import tomllib

from portable_sources import LOCK, ROOT, obtain


def python_notices():
    text = obtain('yt-dlp-notices').read_text(encoding='utf-8-sig')
    entries = []
    for section in re.split(r'^-{20,}\n', text, flags=re.M):
        lines = section.splitlines()
        if not lines or ' | ' not in lines[0]:
            continue
        name, license_name = lines[0].split(' | ', 1)
        fields = dict(line.split(': ', 1) for line in lines[1:] if ': ' in line)
        entries.append(dict(name=name, license=license_name, url=fields['URL'], note=fields.get('Note')))
    if len(entries) != len(re.findall(r'^.+ \| .+$', text, re.M)) or not entries:
        raise ValueError('Review the yt-dlp notice format')
    return entries


def recipe_refs():
    entries = []
    with tarfile.open(obtain('ffmpeg-build')) as archive:
        for member in archive:
            if not member.isfile() or '/scripts.d/' not in member.name or not member.name.endswith('.sh'):
                continue
            body = archive.extractfile(member).read().decode()
            if 'SCRIPT_REPO=' not in body:
                continue
            fields = dict(re.findall(r'^SCRIPT_(REPO|COMMIT|REV)="([^"\n]+)"$', body, re.M))
            ref = fields.get('COMMIT', fields.get('REV'))
            if not ref or not fields.get('REPO', '').startswith('https://'):
                raise ValueError(f'Check upstream recipe {member.name}')
            entries.append(dict(script=member.name.split('/', 1)[1], repo=fields['REPO'],
                                revision=ref, vcs='svn' if 'REV' in fields else 'git'))
    config = (ROOT / 'packaging/ffmpeg-build.txt').read_text()
    return dict(enabled=sorted(re.findall(r'--enable-([a-z0-9_-]+)', config)),
                recipes=sorted(entries, key=lambda x: x['script']))


def cargo_lock():
    with tarfile.open(obtain('deno-source')) as archive:
        packages = tomllib.load(archive.extractfile('deno/Cargo.lock'))['package']
    result = []
    for package in packages:
        entry = dict(name=package['name'], version=package['version'])
        if 'source' in package:
            entry['source'] = package['source']
            if 'checksum' in package:
                entry['sha256'] = package['checksum']
            if entry['source'] == 'registry+https://github.com/rust-lang/crates.io-index':
                entry['url'] = 'https://crates.io/crates/{name}/{version}'.format(**entry)
        else:
            entry['source'] = 'local path in the upstream workspace'
        result.append(entry)
    return result


def review_index(work):
    data = {
        'scope': 'Upstream declarations across platforms. Inclusion in the Windows binaries is unconfirmed.',
        'inputs': {key: LOCK['inputs'][key]['sha256'] for key in
                   ('yt-dlp-notices', 'ffmpeg-build', 'deno-source')},
        'yt-dlp': python_notices(),
        'ffmpeg': recipe_refs(),
        'deno': cargo_lock(),
    }
    output = work / 'dependency-review.json'
    output.write_text(json.dumps(data, indent=2) + '\n')
    return output
