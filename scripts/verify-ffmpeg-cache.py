"""Verify the locked FFmpeg build cache as data. Never follow links or run the recipes."""
import argparse
import hashlib
import json
import re
import sqlite3
import tarfile
import tempfile
import zipfile
from contextlib import closing
from pathlib import Path

from portable_sources import LOCK, ROOT, obtain, verify


def digest(data):
    return hashlib.sha256(data).hexdigest()


def svn_revision(data):
    """Read the base revision range of the two pinned Subversion working copies."""
    with closing(sqlite3.connect(':memory:')) as db:
        db.deserialize(data)
        db.execute('PRAGMA trusted_schema=OFF')
        db.execute('PRAGMA query_only=ON')
        first, last = db.execute('SELECT min(revision), max(revision) FROM nodes WHERE op_depth=0').fetchone()
        if first is None or first != last:
            raise ValueError('Missing or mixed Subversion revisions')
        return str(first)


def inspect_source(stream, stage):
    """Read revision markers without creating any paths supplied by the archive."""
    heads, revisions, tree = {}, {}, {}
    count = 0
    with tarfile.open(fileobj=stream, mode='r|xz', bufsize=1024 * 128) as tar:
        for item in tar:
            if not item.isfile():
                continue
            count += 1
            name = item.name.removeprefix('./')
            if name.split('/')[-2:] == ['.git', 'HEAD']:
                if item.size > 256 or name in heads:
                    raise ValueError(f'Unexpected revision marker: {name}')
                heads[name] = tar.extractfile(item).read().decode().strip()
            elif name.split('/')[-2:] == ['.svn', 'wc.db']:
                if item.size > 32 * 1024 * 1024 or name in revisions:
                    raise ValueError('Unexpected SVN database')
                revisions[name] = svn_revision(tar.extractfile(item).read())
            elif stage == '50-amf':
                # The recipe removes .git and Thirdparty. Compare Git blob identifiers
                # of the remaining files with the reviewed upstream tree.
                if name in tree:
                    raise ValueError('Repeated AMF member')
                blob = hashlib.sha1(f'blob {item.size}\0'.encode(), usedforsecurity=False)
                src = tar.extractfile(item)
                while chunk := src.read(1024 * 1024):
                    blob.update(chunk)
                tree[name] = blob.hexdigest()
    if not count:
        raise ValueError('Empty dependency archive')
    row = dict(regular_files=count)
    if heads:
        row['git_heads'] = heads
    if revisions:
        row['svn_revisions'] = revisions
    if tree:
        row['tree_sha256'] = digest(json.dumps(tree, sort_keys=True, separators=(',', ':')).encode())
    return row


def sources(tar):
    aliases, archives = {}, {}
    prefix = '.cache/downloads/'
    for item in tar:
        if not item.name.startswith(prefix):
            raise ValueError('Unexpected cache directory')
        name = item.name[len(prefix):]
        if item.issym():
            # Only the sibling link that download.sh creates for this exact stage is valid.
            if (not re.fullmatch(r'[A-Za-z0-9._+-]+\.tar\.xz', name) or name in aliases
                    or not re.fullmatch(re.escape(name[:-7]) + r'_[0-9a-f]{64}\.tar\.xz', item.linkname)):
                raise ValueError(f'Invalid cache alias: {name}')
            aliases[name] = item.linkname
            continue
        if not item.isfile() or not re.fullmatch(r'[A-Za-z0-9._+-]+_[0-9a-f]{64}\.tar\.xz', name) or name in archives:
            raise ValueError(f'Invalid cache archive: {name}')
        with tempfile.TemporaryFile() as staging:
            h = hashlib.sha256()
            src = tar.extractfile(item)
            while chunk := src.read(1024 * 1024):
                staging.write(chunk)
                h.update(chunk)
            staging.seek(0)
            details = inspect_source(staging, name.rsplit('_', 1)[0])
            archives[name] = dict(archive=name, bytes=item.size, sha256=h.hexdigest(), **details)
    if not archives or len(aliases) != len(archives) or set(aliases.values()) != archives.keys():
        raise ValueError('Dangling alias or unreferenced archive in FFmpeg cache')
    return {name[:-7]: archives[target] for name, target in aliases.items()}


def download_key(script):
    """Model the locked recipe's literal default_dl and echo forms without evaluating shell."""
    values = dict(re.findall(r'^SCRIPT_(\w+)="([^"\n]+)"$', script, re.M))
    body = re.search(r'^ffbuild_dockerdl\(\) \{\n(.*?)^\}', script, re.M | re.S)
    statements = body[1].splitlines() if body else ['default_dl .']
    lines = []
    for line in map(str.strip, statements):
        if line.startswith('default_dl '):
            line = 'git-mini-clone "$SCRIPT_REPO" "$SCRIPT_COMMIT" "' + line.split()[1] + '"'
        elif line.startswith("echo '") and line.endswith("'"):
            lines.append(line[6:-1])
            continue
        elif line.startswith('echo "') and line.endswith('"'):
            # In the pinned shaderc recipe $? follows a successful default_dl.
            line = line[6:-1].replace('exit $?', 'exit 0').replace(r'\"', '"')
        elif not line or line.startswith('#'):
            continue
        else:
            raise ValueError(f'Unsupported download instruction: {line}')
        lines.append(re.sub(r'\$\{?SCRIPT_(\w+)\}?', lambda match: values[match[1]], line))
    return digest(('\n'.join(lines) + '\n').encode())


def check_stage(stage, row, script, pin):
    fields = dict(re.findall(r'^SCRIPT_(\w+)="([^"\n]+)"$', script, re.M))
    ref = fields.get('COMMIT', fields.get('REV'))
    if row['archive'] != f'{stage}_{download_key(script)}.tar.xz':
        raise ValueError(f'Wrong download instruction key: {stage}')
    if stage == '50-amf':
        amf = pin['amf']
        if (amf['revision'] != ref or amf['files'] != row['regular_files']
                or amf['normalized_paths_and_blob_ids_sha256'] != row['tree_sha256']):
            raise ValueError('Unexpected AMF tree')
        method = 'upstream tree after recipe exclusions'
    elif 'REV' in fields:
        if row.get('svn_revisions') != {'.svn/wc.db': ref}:
            raise ValueError(f'Unexpected SVN revision: {stage}')
        method = 'SVN base revision'
    else:
        tag = pin['tags'].get(stage)
        if tag and tag['ref'] != ref:
            raise ValueError(f'Unexpected tag: {stage}')
        expected = tag['commit'] if tag else ref
        path = {'45-opencl': 'headers/', '50-ffnvcodec': 'ffnvcodec/'}.get(stage, '')
        if row.get('git_heads', {}).get(path + '.git/HEAD') != expected:
            raise ValueError(f'Unexpected checkout: {stage}')
        method = 'resolved tag' if tag else 'Git HEAD'
    row.update(repository=fields['REPO'], revision=ref, checked_by=method)


def correlate(rows, pin):
    scripts, patches = {}, {}
    with tarfile.open(obtain('ffmpeg-build')) as tar:
        for item in tar:
            if not item.isfile():
                continue
            name = item.name.split('/', 1)[1]
            if name.endswith('.sh') and name.startswith(('scripts.d/', 'variants/defaults-gpl.')):
                scripts[name] = tar.extractfile(item).read().decode()
            if name.startswith('patches/') and name.endswith('.patch'):
                patches[name] = digest(tar.extractfile(item).read())
    matched = set()
    for path, body in scripts.items():
        if not re.search('^SCRIPT_REPO=', body, re.M):
            continue
        stage = Path(path).stem
        if stage not in rows or stage in matched:
            raise ValueError(f'Missing or repeated stage: {stage}')
        check_stage(stage, rows[stage], body, pin)
        rows[stage]['script'] = path
        matched.add(stage)
    if sorted(rows.keys() - matched) != pin['unreferenced_stages']:
        raise ValueError('Review unmatched cache entries')
    config = (ROOT / 'packaging/ffmpeg-build.txt').read_text().split('configuration: ', 1)[1].splitlines()[0]
    flags = {}
    for flag in re.findall(r'--enable-([\w-]+)', config):
        hits = [path for path, source in scripts.items() if re.search(r'--enable-' + flag + r'(?![\w-])', source)]
        if len(hits) != 1:
            raise ValueError(f'Unresolved configure option: {flag}')
        flags[flag] = hits[0]
    binaries = {}
    with zipfile.ZipFile(obtain('ffmpeg')) as bundle:
        for exe in ('ffmpeg.exe', 'ffprobe.exe'):
            entry = LOCK['files'][exe]
            body = bundle.read(entry['member'])
            if digest(body) != entry['sha256'] or config.encode() not in body:
                raise ValueError(f'Unexpected binary or configuration: {exe}')
            binaries[exe] = entry['sha256']
    return dict(artifact=pin['sha256'], recipe=pin['recipe'], binaries=binaries, flags=flags,
                recipe_patches=patches, unreferenced_stages=pin['unreferenced_stages'], files=rows)


def inventory(path):
    record = json.loads((ROOT / 'packaging/ffmpeg-cache.json').read_text())
    if record['recipe'] != LOCK['inputs']['ffmpeg-build']['version']:
        raise ValueError('FFmpeg recipe has changed')
    if path.stat().st_size != record['bytes']:
        raise ValueError('Unexpected cache ZIP size')
    verify(path, record['sha256'])
    with zipfile.ZipFile(path) as archive:
        items = archive.infolist()
        if len(items) != 1 or items[0].filename != 'cache.tar.gz':
            raise ValueError('Check the inner cache archive layout')
        with archive.open(items[0]) as stream, tarfile.open(fileobj=stream, mode='r|gz', bufsize=1024 * 128) as tar:
            rows = sources(tar)
    return correlate(rows, record)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('zip', type=Path)
    report = json.dumps(inventory(parser.parse_args().zip), indent=2, sort_keys=True) + '\n'
    expected = json.loads((ROOT / 'packaging/ffmpeg-cache.json').read_text())['report_sha256']
    if digest(report.encode()) != expected:
        raise ValueError('The regenerated inventory differs from the reviewed output')
    print(report, end='')
