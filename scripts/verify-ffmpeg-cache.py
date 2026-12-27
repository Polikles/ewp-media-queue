"""Check a locally supplied GitHub Actions download-cache ZIP without extracting or running it."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile
import zipfile

from portable_sources import LOCK, ROOT, verify


def inventory(path):
    record = json.loads((ROOT / 'packaging/ffmpeg-cache.json').read_text())
    if record['recipe'] != LOCK['inputs']['ffmpeg-build']['version']:
        raise ValueError('FFmpeg recipe has changed')
    if path.stat().st_size != record['bytes']:
        raise ValueError('Unexpected cache ZIP size')
    verify(path, record['sha256'])
    rows = {}
    with zipfile.ZipFile(path) as archive:
        items = archive.infolist()
        if len(items) != 1 or items[0].filename not in ('cache.tar.gz', '.cache/cache.tar.gz'):
            raise ValueError('Check the inner cache archive layout')
        with archive.open(items[0]) as stream, tarfile.open(fileobj=stream, mode='r|gz') as tar:
            for file in tar:
                if file.isdir():
                    continue
                prefix = '.cache/downloads/'
                name = file.name.removeprefix(prefix)
                if (not file.isfile() or not file.name.startswith(prefix) or name in rows
                        or set(name.split('/')) & {'', '.', '..'} or '\\' in name):
                    raise ValueError('Unexpected source archive member')
                rows[name] = dict(bytes=file.size, sha256=hashlib.file_digest(tar.extractfile(file), 'sha256').hexdigest())
    if not rows:
        raise ValueError('No sources in cache')
    return dict(artifact=record['sha256'], recipe=record['recipe'], files=rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('zip', type=Path)
    print(json.dumps(inventory(parser.parse_args().zip), indent=2, sort_keys=True))
