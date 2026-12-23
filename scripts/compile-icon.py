"""Compile original SVG artwork into a Windows icon in WSL."""

import argparse
from pathlib import Path
import struct
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='SVG with a sibling named <stem>-small.svg')
    parser.add_argument('target', type=Path, help='Output ICO')
    args = parser.parse_args()
    small = args.source.with_name(args.source.stem + '-small.svg')
    sizes = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
    header = bytearray(struct.pack('<HHH', 0, 1, len(sizes)))
    offset = len(header) + 16 * len(sizes)
    payload = bytearray()
    with tempfile.TemporaryDirectory() as work:
        for size in sizes:
            png = Path(work) / f'{size}.png'
            subprocess.run(['gdk-pixbuf-thumbnailer', '-s', str(size),
                            small if size <= 24 else args.source, png], check=True)
            data = png.read_bytes()
            if data[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', data, 16) != (size, size):
                parser.error(f'Invalid raster for {size}px')
            dim = size % 256
            header.extend(struct.pack('<BBBBHHII', dim, dim, 0, 0, 1, 32, len(data), offset))
            payload.extend(data)
            offset += len(data)
    args.target.write_bytes(header + payload)


if __name__ == '__main__':
    main()
