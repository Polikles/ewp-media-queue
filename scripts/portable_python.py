"""Inventory the pinned Windows yt-dlp archive without importing bundled code."""
import hashlib
import json
import re
import struct
import zlib

from portable_sources import LOCK, obtain


def members(data):
    # PyInstaller CArchive cookie and table, big-endian, PyInstaller 2.1+.
    cookie = struct.Struct('!8sIIII64s')
    header = struct.Struct('!IIIIBc')
    magic = b'MEI\014\013\012\013\016'
    end = data.rindex(magic)
    _, length, offset, size, version, library = cookie.unpack_from(data, end)
    start = end + cookie.size - length
    pos = start + offset
    if start < 0 or pos + size != end or version != 314 or library.rstrip(b'\0') != b'python314.dll':
        raise ValueError('Recheck the PyInstaller archive layout and Python version')
    while pos < end:
        if pos + header.size > end:
            raise ValueError('Truncated PyInstaller table')
        n, at, packed, length, compressed, kind = header.unpack_from(data, pos)
        if (n <= header.size or pos + n > end or at + packed > offset
                or length > 64 * 1024 * 1024 or compressed not in (0, 1)):
            raise ValueError('Invalid PyInstaller record')
        name = data[pos + header.size:pos + n].rstrip(b'\0').decode().replace('\\', '/')
        raw = data[start + at:start + at + packed]
        if compressed:
            stream = zlib.decompressobj()
            raw = stream.decompress(raw, length + 1)
            if not stream.eof or stream.unused_data:
                raise ValueError('Invalid compressed PyInstaller member')
        if len(raw) != length:
            raise ValueError('Unexpected PyInstaller member size')
        yield name, kind.decode(), raw
        pos += n


def bundle_notices():
    inventory = {}
    notices = {}
    packages = {'websockets': 'websockets', 'curl_cffi': 'curl-cffi'}
    for name, kind, body in members(obtain('yt-dlp').read_bytes()):
        if name in inventory:
            raise ValueError(f'Duplicate PyInstaller member {name}')
        record = dict(type=kind, bytes=len(body), sha256=hashlib.sha256(body).hexdigest())
        if name.endswith('.dll'):
            # Retain version strings only where the resource exposes a numeric version.
            field = 'ProductVersion'.encode('utf-16le')
            if field in body:
                text = body.split(field, 1)[1][:80].decode('utf-16le', errors='replace').lstrip('\0').split('\0')[0]
                if re.fullmatch(r'[0-9]+(?:\.[0-9]+)+', text):
                    record['product_version'] = text
        inventory[name] = record
        if name == 'THIRD_PARTY_LICENSES.txt':
            if body.replace(b'\r\n', b'\n') != obtain('yt-dlp-notices').read_bytes().replace(b'\r\n', b'\n'):
                raise ValueError('Bundled yt-dlp notices differ from the release notices')
        for module, key in packages.items():
            version = LOCK['inputs'][key]['version']
            prefix = f'{module}-{version}.dist-info/'
            if name == prefix + 'licenses/LICENSE':
                notices[f'yt-dlp/{key}-LICENSE.txt'] = body
            if name == prefix + 'METADATA' and f'Version: {version}'.encode() not in body.splitlines():
                raise ValueError(f'Recheck {module} version')
    if (inventory['python314.dll']['product_version'] != LOCK['inputs']['cpython']['version']
            or 'THIRD_PARTY_LICENSES.txt' not in inventory or len(notices) != len(packages)
            or any(f"{mod}-{LOCK['inputs'][key]['version']}.dist-info/METADATA" not in inventory
                   for mod, key in packages.items())):
        raise ValueError('Recheck the pinned Windows Python dependencies')
    report = dict(scope='PyInstaller outer archive. Nested modules and static libraries require separate review.',
                  executable=LOCK['inputs']['yt-dlp']['sha256'], members=inventory)
    notices['yt-dlp/bundle.json'] = (json.dumps(report, indent=2) + '\n').encode()
    return notices
