"""Read the pinned Python indexes as data. Never load code objects or import the bundle."""
import hashlib
import io
import re
import struct
import tarfile
import zipfile

from portable_sources import obtain


def pyz_index(data):
    # Restricted reader for only the list, tuples, literal names, integers and
    # integer references used by this Python 3.14 PyInstaller table.
    if len(data) < 17 or data[:8] != b'PYZ\0+\x0e\r\n':
        raise ValueError('Unexpected PYZ version')
    pos = start = struct.unpack_from('!I', data, 8)[0]
    if not 12 <= start <= len(data) - 5:
        raise ValueError('Invalid PYZ table offset')
    refs = []

    def take(size):
        nonlocal pos
        if size < 0 or pos + size > len(data):
            raise ValueError('Truncated PYZ table')
        pos += size
        return data[pos - size:pos]

    def word():
        return int.from_bytes(take(4), 'little', signed=True)

    def number():
        tag = take(1)[0]
        n = word()
        if tag == ord('r') and 0 <= n < len(refs) and isinstance(refs[n], int):
            return refs[n]
        if tag & 127 != ord('i'):
            raise ValueError('Unexpected PYZ integer reference')
        if tag & 128:
            refs.append(n)
        return n

    if take(1) != b'[':
        raise ValueError('Expected PYZ list')
    count = word()
    if not 0 < count <= 100_000:
        raise ValueError('Unexpected PYZ entry count')
    result = {}
    ranges = []
    for _ in range(count):
        pair = take(2)
        if pair == b'\xa9\x02':
            refs.append(None)
        elif pair != b')\x02':
            raise ValueError('Expected PYZ name pair')
        tag = take(1)[0]
        if chr(tag & 127) not in 'zZ':
            raise ValueError('Expected short ASCII module name')
        name = take(take(1)[0]).decode('ascii')
        if not re.fullmatch(r'[\w-]+(?:\.[\w-]+)*', name) or name in result:
            raise ValueError('Invalid or repeated PYZ module name')
        if tag & 128:
            refs.append(name)
        if take(2) != b')\x03':
            raise ValueError('Expected PYZ location')
        kind, offset, size = number(), number(), number()
        if kind not in (0, 1, 3) or size < 0 or (kind == 3) != (size == 0):
            raise ValueError('Unexpected PYZ entry type or size')
        if not 12 <= offset <= offset + size <= start:
            raise ValueError('Invalid PYZ payload range')
        if size:
            ranges.append((offset, offset + size))
        result[name] = dict(kind=kind, compressed_bytes=size,
                            compressed_sha256=hashlib.sha256(data[offset:offset + size]).hexdigest())
    # The pinned writer reserves 17 bytes before the first compressed block.
    cursor = 17
    if data[12:17] != bytes(5):
        raise ValueError('Unexpected PYZ padding')
    for first, last in sorted(ranges):
        if first != cursor:
            raise ValueError('Overlapping or missing PYZ payload')
        cursor = last
    if cursor != start or pos != len(data):
        raise ValueError('Unaccounted PYZ data')
    return result


def compare_nested(pyz, base, paths):
    modules = pyz_index(pyz)
    library = {}
    with zipfile.ZipFile(io.BytesIO(base)) as z:
        for record in z.infolist():
            name = record.filename
            if (not re.fullmatch(r'[\w/]+\.pyc', name) or name in library
                    or record.file_size > 8 * 1024 * 1024):
                raise ValueError('Unexpected base library record')
            library[name] = dict(sha256=hashlib.sha256(z.read(record)).hexdigest())

    origins = {}

    def add(key, path, relative):
        if relative.endswith('.py'):
            origins.setdefault(relative, []).append(dict(input=key, path=path))

    for key, prefix in [('cpython', 'Lib/'), ('yt-dlp-source', 'yt_dlp/')]:
        with tarfile.open(obtain(key)) as src:
            for item in src:
                _, _, rel = item.name.partition('/')
                if item.isfile() and rel.startswith(prefix):
                    add(key, item.name, rel.removeprefix('Lib/'))
    for key, path in paths.items():
        if key.endswith('-wheel'):
            with zipfile.ZipFile(path) as wheel:
                for name in wheel.namelist():
                    add(key, name, name)
    for name, row in modules.items():
        relative = name.replace('.', '/') + ('/__init__.py' if row['kind'] == 1 else '.py')
        row['candidates'] = origins.get(relative, []) if row['kind'] != 3 else []
    for name, row in library.items():
        row['candidates'] = origins.get(name[:-1], [])
    return dict(pyz=modules, base_library=library,
                scope='Exact nested member digests and case-sensitive source path candidates. '
                      'Path matches do not establish bytecode identity or native linkage.')
