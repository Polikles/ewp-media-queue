"""Read secondary checkout markers and preserve notices from the pinned FFmpeg cache."""

import argparse
from concurrent.futures import ProcessPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import tarfile
import tempfile
import tomllib
import zipfile

from portable_sources import CACHE, ROOT, verify


def extract_checked(cache, inventory, folder):
    """Retain the original compressed inputs. Never extract their internal paths."""
    pin = json.loads((ROOT / 'packaging/ffmpeg-cache.json').read_text())
    verify(inventory, pin['report_sha256'])
    rows = json.loads(inventory.read_text())['files']
    stages = {v['archive']: (k, v) for k, v in rows.items() if k not in pin['unreferenced_stages']}
    if len(stages) + len(pin['unreferenced_stages']) != len(rows):
        raise ValueError('Repeated source archive')
    folder.mkdir(parents=True, exist_ok=True)
    jobs = []
    for name, (stage, row) in stages.items():
        if not re.fullmatch(r'[\w.+-]+_[0-9a-f]{64}\.tar\.xz', name):
            raise ValueError('Unexpected archive name')
        jobs.append((stage, folder / name, row['sha256']))
    if not all(path.exists() for _, path, _ in jobs):
        verify(cache, pin['sha256'])
        with zipfile.ZipFile(cache) as z, z.open('cache.tar.gz') as stream, \
                tarfile.open(fileobj=stream, mode='r|gz', bufsize=1024 * 128) as tar:
            for item in tar:
                if not item.isfile() or not item.name.startswith('.cache/downloads/'):
                    continue
                name = item.name.removeprefix('.cache/downloads/')
                if name not in stages:
                    continue
                row = stages[name][1]
                target = folder / name
                if target.exists():
                    continue
                if item.size != row['bytes']:
                    raise ValueError('Unexpected archive length')
                with tempfile.TemporaryDirectory(dir=folder) as temp:
                    tmp = Path(temp) / 'source'
                    with tmp.open('wb') as out, tar.extractfile(item) as source:
                        while chunk := source.read(1024 * 1024):
                            out.write(chunk)
                    verify(tmp, row['sha256'])
                    tmp.replace(target)
    return jobs


def scan(job):
    stage, path, sha = job
    verify(path, sha)
    notice = re.compile(r'^(?:licen[cs]es?|copying|notices?|authors|copyright|unlicense|patents)(?:$|[-_. ])', re.I)
    texts, files, omitted, markers, modules, locks = {}, {}, [], {}, {}, {}
    expected, observed, packages, vendored = {}, {}, {}, {}
    with tarfile.open(path, 'r|xz', bufsize=256 * 1024) as tar:
        for member in tar:
            if not member.isfile():
                continue
            name = member.name.removeprefix('./')
            leaf = name.split('/')[-1]
            if name == 'Cargo.lock':
                data = tar.extractfile(member).read()
                for p in tomllib.loads(data.decode())['package']:
                    if 'checksum' in p:
                        packages[p['name'] + '-' + p['version']] = p['checksum']
                locks[name] = hashlib.sha256(data).hexdigest()
                continue
            if stage == '99-librsvg' and name.startswith('vendor/'):
                data = tar.extractfile(member).read()
                crate, _, path_in_crate = name.removeprefix('vendor/').partition('/')
                if path_in_crate == '.cargo-checksum.json':
                    check = json.loads(data)
                    vendored[crate] = check['package']
                    for child, digest in check['files'].items():
                        expected[f'{name.rsplit("/", 1)[0]}/{child}'] = digest
                else:
                    observed[name] = hashlib.sha256(data).hexdigest()
                if leaf == 'Cargo.lock' or leaf.endswith('.wrap') or leaf in ('go.sum', 'package-lock.json'):
                    locks[name] = hashlib.sha256(data).hexdigest()
                if not notice.match(leaf):
                    continue
            else:
                data = None
            if data is None and (leaf in ('Cargo.lock', 'go.sum', 'package-lock.json') or leaf.endswith('.wrap')):
                locks[name] = hashlib.file_digest(tar.extractfile(member), 'sha256').hexdigest()
            if (name.endswith('/.git/HEAD') or name.endswith('/HEAD') and '/.git/modules/' in '/' + name) and member.size < 256:
                head = tar.extractfile(member).read().decode().strip()
                if re.fullmatch(r'[0-9a-f]{40}', head):
                    markers[name] = head
            if leaf == '.gitmodules' and member.size < 256 * 1024:
                data = tar.extractfile(member).read()
                modules[name] = sorted(re.findall(r'^\s*path\s*=\s*(.+?)\s*$', data.decode('utf-8', 'replace'), re.M))
            if stage == '50-ffnvcodec' and name.endswith('.h'):
                data = tar.extractfile(member).read(4096)
                if not data.startswith(b'/*') or b'Permission is hereby granted' not in data or b'*/' not in data:
                    raise ValueError(f'Check header notice in {name}')
                data = data[:data.index(b'*/') + 2]
                digest = hashlib.sha256(data).hexdigest()
                files[name + '#leading-comment'] = digest
                texts[digest] = data
                continue
            if not notice.match(leaf) or '.git' in name.split('/') or '.svn' in name.split('/'):
                continue
            if member.size > 2_000_000 or leaf.lower().endswith(('.c','.cc','.py','.rs','.h','.js','.sh','.cpp','.inl','.pl')):
                omitted.append(name)
                continue
            if data is None:
                data = tar.extractfile(member).read()
            if not data.strip() or b'\0' in data:
                omitted.append(name)
                continue
            digest = hashlib.sha256(data).hexdigest()
            if name in files:
                raise ValueError('Duplicate notice path')
            files[name] = digest
            texts[digest] = data
    if stage == '99-librsvg':
        if not packages or packages != vendored or not expected or expected != observed:
            raise ValueError(f'Check vendor files {len(packages)} {len(vendored)} {len(expected)} {len(observed)} '
                             f'{sorted(set(packages.items()) ^ set(vendored.items()))[:2]} '
                             f'{sorted(set(expected.items()) ^ set(observed.items()))[:2]}')
    return stage, dict(archive_sha256=sha, module_heads=markers, declared_submodules=modules,
                       cargo_packages=packages, verified_vendor_files=len(observed),
                       locks=locks, notices=files, skipped_candidates=omitted), texts


def build(cache, inventory):
    pinned = json.loads((ROOT / 'packaging/ffmpeg-cache.json').read_text())
    folder = CACHE / 'ffmpeg-inputs' / pinned['sha256']
    output = folder / 'review'
    jobs = extract_checked(cache, inventory, folder)
    print(f'Inspecting {len(jobs)} verified source archives', flush=True)
    stages, texts = {}, {}
    with ProcessPoolExecutor(max_workers=5) as pool:
        for stage, row, sources in pool.map(scan, jobs):
            stages[stage] = row
            texts.update(sources)
    report = dict(cache_sha256=pinned['sha256'], inventory_sha256=pinned['report_sha256'],
                  scope='Cross-platform recipe inputs. VCS markers, lock files and candidate notices are not proof of linkage or completeness.',
                  stages=stages)
    output.mkdir(parents=True, exist_ok=True)
    (output / 'ffmpeg-secondary.json').write_bytes((json.dumps(report, sort_keys=True, indent=2) + '\n').encode())
    with (output / 'ffmpeg-notices.txt').open('wb') as stream:
        stream.write(b'FFmpeg source inputs. Match exact files by SHA-256 in ffmpeg-secondary.json.\n')
        for digest, data in sorted(texts.items()):
            stream.write(f'\n===== SHA-256 {digest} ({len(data)} bytes) =====\n'.encode() + data + b'\n')
    print(len(texts), 'unique notice candidates')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('cache', type=Path)
    parser.add_argument('inventory', type=Path)
    args = parser.parse_args()
    build(args.cache, args.inventory)
