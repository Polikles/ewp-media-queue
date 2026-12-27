"""Validate the UI artwork in a finished Windows build from the same WSL environment."""

from pathlib import Path
import shutil
import tempfile
from xml.etree import ElementTree

from ui_icons import BUTTONS, SCALES, SIZES, render_icons


ROOT = Path(__file__).resolve().parents[1]


def main():
    source = ROOT / 'ytdlp-interface/brand/ui'
    gui = (ROOT / 'dist/01 - Start EwP Media Queue.exe').read_bytes()
    cli = (ROOT / 'dist/ewp-fetch.exe').read_bytes()
    if {svg.stem for svg in source.glob('*.svg')} != set(SIZES):
        raise ValueError('UI master filenames do not match the renderer')
    for svg in source.glob('*.svg'):
        if ElementTree.parse(svg).getroot().get('viewBox') != '0 0 24 24':
            raise ValueError(f'Unexpected drawing grid in {svg.name}')

    with tempfile.TemporaryDirectory() as work:
        project = Path(work)
        shutil.copytree(source, project / 'brand/ui')
        render_icons(project)
        frames = list((project / 'ui-frames').glob('*.png'))
        expected = 2 * len(SCALES) * (len(SIZES) + len(BUTTONS))
        if len(frames) != expected:
            raise ValueError(f'Expected {expected} frames, found {len(frames)}')
        for frame in frames:
            name = frame.stem.upper().encode('utf-16le')
            data = frame.read_bytes()
            if name not in gui or data not in gui:
                raise ValueError(f'Missing GUI resource or out-of-date artwork for {frame.name}')
            if name in cli or data in cli:
                raise ValueError(f'Unexpected CLI resource for {frame.name}')
    print(f'Checked {len(SIZES)} UI masters and {expected} Windows PNG frames.')


if __name__ == '__main__':
    main()
