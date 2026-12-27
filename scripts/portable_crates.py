"""Read Deno's published Rust dependency archives without building third-party code."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
import re
import tarfile
import tempfile
import time
import tomllib
from urllib.error import URLError
from urllib.request import urlopen

from portable_inventory import cargo_lock
from portable_sources import CACHE, LOCK, ROOT, obtain_item, verify


def source(package):
    name, version = package['name'], package['version']
    if not (re.fullmatch(r'[A-Za-z0-9_-]+', name) and re.fullmatch(r'[0-9][A-Za-z0-9.+-]*', version)
            and re.fullmatch('[a-f0-9]{64}', package['sha256'])):
        raise ValueError('Unexpected crate identifier')
    filename = f'{name}-{version}.crate'
    return CACHE / 'crates' / package['sha256'] / filename, f'https://static.crates.io/crates/{name}/{filename}'


def acquire(package, fetch=False):
    archive, url = source(package)
    if not archive.exists():
        if not fetch or os.environ.get('EWP_OFFLINE') == '1':
            raise ValueError(f'Missing {archive.name}. Run python3 scripts/portable_crates.py --fetch first.')
        archive.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=archive.parent) as tmp:
            stage = Path(tmp) / 'download'
            for attempt in range(4):
                try:
                    with urlopen(url, timeout=60) as response, stage.open('wb') as out:
                        if not response.url.startswith('https://'):
                            raise ValueError('Insecure redirect')
                        while chunk := response.read(1024 * 1024):
                            if out.tell() + len(chunk) > 64 * 1024 * 1024:
                                raise ValueError(f'Oversized crate: {archive.name}')
                            out.write(chunk)
                    break
                except (URLError, TimeoutError):
                    if attempt == 3:
                        raise
                    time.sleep(2 ** (attempt + 1))
            verify(stage, package['sha256'])
            stage.replace(archive)
    verify(archive, package['sha256'])
    return archive


def registry_packages():
    return [p for p in cargo_lock() if 'url' in p]


def populate(package):
    try:
        acquire(package, fetch=True)
    except (OSError, ValueError) as error:
        return f"{package['name']} {package['version']}: {error}"



def crate_notices():
    """Keep verbatim notices once and identify all packages that supplied each text."""
    texts = {}
    packages = []
    notice = re.compile(r'^(?:licen[cs]es?|copying|notice[s]?|authors|copyright|unlicense)'
                        r'(?:$|[-_. ])', re.I)
    # Repository texts are candidates. Never silently treat them as in-archive notices.
    extra = json.loads((ROOT / 'packaging/crate-repositories.json').read_text())
    candidates = {name: entry for entry in extra for name in entry['crates']}
    if len(candidates) != sum(len(entry['crates']) for entry in extra):
        raise ValueError('Duplicate crate notice mapping')
    for package in registry_packages():
        archive = acquire(package)
        root = archive.stem + '/'
        manifest = None
        revision = None
        files = {}
        with tarfile.open(archive, 'r|gz') as tar:
            for item in tar:
                if not item.isfile() or not item.name.startswith(root):
                    continue
                path = item.name[len(root):]
                if path == 'Cargo.toml':
                    manifest = tomllib.load(tar.extractfile(item))['package']
                elif path == '.cargo_vcs_info.json':
                    revision = json.load(tar.extractfile(item)).get('git', {})
                elif notice.match(path.split('/')[-1]) and not path.endswith(('.rs', '.py', '.c', '.js', '.cc', '.h', '.sh', '.pm')):
                    if item.size > 2_000_000 or path in files:
                        raise ValueError(f'Check notice {item.name}')
                    data = tar.extractfile(item).read()
                    if not data.strip() or b'\x00' in data:
                        raise ValueError(f'Check text {item.name}')
                    digest = hashlib.sha256(data).hexdigest()
                    files[path] = digest
                    texts[digest] = data
        if not manifest or manifest['name'] != package['name'] or manifest['version'] != package['version']:
            raise ValueError(f'Unexpected package metadata in {archive.name}')
        candidate = candidates.pop(archive.stem, None)
        if candidate:
            repo = re.fullmatch(r'https://github.com/([\w.-]+/[\w.-]+)(?:/.*)?', manifest['repository'])
            if (not repo or not revision or revision.get('dirty') or files
                    or not candidate['url'].startswith('https://raw.githubusercontent.com/'
                                                      + repo[1].removesuffix('.git') + '/' + revision['sha1'] + '/')):
                raise ValueError(f'Check upstream repository match for {archive.stem}')
            item = dict(candidate, filename='repository-notice.txt', version=package['version'])
            texts[item['sha256']] = obtain_item(archive.stem, item).read_bytes()
            candidate = {key: item[key] for key in ('sha256', 'url')}
        packages.append(dict(name=package['name'], version=package['version'], url=source(package)[1],
                             sha256=package['sha256'], license=manifest.get('license'),
                             license_file=manifest.get('license-file'), files=files, repository_candidate=candidate))
    if candidates:
        raise ValueError(f'Unmatched crate notices: {list(candidates)}')
    index = dict(scope='Cargo.lock across targets and features. Presence does not establish Windows linkage. '
                       'Missing files and additional terms require review before redistribution.',
                 deno_source=LOCK['inputs']['deno-source']['sha256'], packages=packages)
    body = bytearray(b'Crate notice texts keyed by SHA-256. See registry.json for attribution and original paths.\n')
    for digest, data in sorted(texts.items()):
        body.extend(f'\n===== SHA-256 {digest} ({len(data)} bytes) =====\n'.encode() + data + b'\n')
    return {'deno/registry.json': (json.dumps(index, indent=2) + '\n').encode(),
            'deno/registry-notices.txt': bytes(body)}

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fetch', action='store_true', help='cache archives listed in the pinned Deno Cargo.lock')
    args = parser.parse_args()
    packages = registry_packages()
    if args.fetch:
        with ThreadPoolExecutor(max_workers=4) as pool:
            failures = []
            for number, error in enumerate(pool.map(populate, packages), 1):
                if error:
                    print(error, flush=True)
                    failures.append(error)
                if number % 100 == 0:
                    print(f'Checked {number}/{len(packages)}', flush=True)
            if failures:
                raise SystemExit(f'Failed to verify {len(failures)} crates')
    if args.fetch:
        # Candidate archives are verified independently as well.
        for item in json.loads((ROOT / 'packaging/crate-repositories.json').read_text()):
            obtain_item(item['crates'][0], dict(item, filename='repository-notice.txt', version='repository'))
    notices = crate_notices()
    rows = json.loads(notices['deno/registry.json'])['packages']
    print(f'{len(rows)} registry packages, {sum(not r["files"] for r in rows)} without matched files')
