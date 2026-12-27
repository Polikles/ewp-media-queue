"""Render EwP UI glyphs into the temporary Windows resource tree in WSL."""

from pathlib import Path
import re
import struct
import subprocess

BUTTONS = ('label', 'clear')
METADATA = ('json', 'object', 'array', 'text', 'number', 'bool', 'null')
MESSAGES = ('info', 'question', 'warning', 'error')
SIZES = {**dict.fromkeys(BUTTONS + METADATA, 16), 'link': 18, **dict.fromkeys(MESSAGES, 48)}
SCALES = range(100, 301, 25)

# The master SVGs use the dark palette. Keep geometry identical in both themes.
LIGHT = {
    '#68efac': '#006546', '#8acfee': '#146386', '#b3c1ff': '#384f98',
    '#ffca69': '#925100', '#ff8c8a': '#a92f39', '#e3eaf3': '#11242a',
    '#aebccc': '#405155', '#0b1922': '#fffdf6',
}
DISABLED = {'dark': '#73808e', 'light': '#838e8b'}


def colorize(svg, theme, disabled):
    def color(match):
        source = match[0].lower()
        if source not in LIGHT:
            raise ValueError(f'Unmapped UI icon color {source}')
        if disabled:
            return DISABLED[theme]
        return LIGHT[source] if theme == 'light' else source

    return re.sub(r'#[0-9a-fA-F]{6}\b', color, svg)


def render_icons(project):
    """Use only the staged source tree. Return the resource include for llvm-rc."""
    source = project / 'brand/ui'
    out = project / 'ui-frames'
    out.mkdir(exist_ok=True)
    resources = []
    for name, base in SIZES.items():
        svg = (source / f'{name}.svg').read_text(encoding='utf-8')
        for theme in ('dark', 'light'):
            for state in (('', '_disabled') if name in BUTTONS else ('',)):
                key = f'ui_{theme}_{name}{state}'
                colored = out / f'{key}.svg'
                colored.write_text(colorize(svg, theme, bool(state)), encoding='utf-8')
                for scale in SCALES:
                    px = (base * scale + 50) // 100
                    resource = f'{key}_{scale}'
                    png = out / f'{resource}.png'
                    subprocess.run(['gdk-pixbuf-thumbnailer', '-s', str(px), colored, png], check=True)
                    data = png.read_bytes()
                    if data[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', data, 16) != (px, px):
                        raise ValueError(f'Invalid raster for {resource}')
                    resources.append(f'{resource.upper()} RCDATA "ui-frames/{png.name}"\n')
    (project / 'ui-frames.rc').write_text(''.join(resources), encoding='ascii')
