"""Build the public EN/PL site locally. Never publish or copy the checkout."""
import html
import json
from pathlib import Path
import re
import shutil
import tempfile
from urllib.parse import unquote, urlsplit

from markdown_it import MarkdownIt


ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / 'site'
APP = ROOT / 'ytdlp-interface'
OUTPUT = ROOT / 'dist/pages'
VERSION = re.search(r'YTDLP_INTERFACE_VERSION "([a-zA-Z0-9.-]+)"', (APP / 'version.h').read_text())[1]
GUIDES = {'guide.md': 'guide.html', 'pl/guide.md': 'guide-pl.html', 'cli.md': 'cli.html'}
HOMES = {'en': 'index.html', 'pl': 'pl.html'}


def template(name, values):
    return re.sub(r'{{(\w+)}}', lambda m: values[m[1]], (SITE / name).read_text())


def guide(source):
    text = (ROOT / 'docs' / source).read_text()
    md = MarkdownIt('commonmark', {'html': False}).enable('table')
    tokens = md.parse(text)
    for i, token in enumerate(tokens):
        if token.type == 'heading_open':
            label = tokens[i + 1].content.strip().lower()
            token.attrSet('id', re.sub(r'[^\w -]', '', label).replace(' ', '-'))
        for child in token.children or ():
            if child.type not in ('image', 'link_open'):
                continue
            key = 'src' if child.type == 'image' else 'href'
            link = child.attrGet(key)
            if link.startswith(('#', 'https://')):
                continue
            target, _, anchor = link.partition('#')
            path = ((ROOT / 'docs' / source).parent / target).resolve().relative_to(ROOT / 'docs').as_posix()
            child.attrSet(key, GUIDES.get(path, path) + ('#' + anchor if anchor else ''))
    return '<article class="wrap prose">' + md.renderer.render(tokens, md.options, {}) + '</article>'


def render(folder):
    for source in [SITE / 'theme.js', SITE / 'style.css', APP / 'brand/media-queue.svg',
                   APP / 'brand/CREDITS.txt', APP / 'brand/LICENSE-ASSETS.txt',
                   APP / 'fonts/Montserrat-Variable.ttf', APP / 'fonts/OFL.txt']:
        shutil.copyfile(source, folder / source.name)
    shutil.copyfile(ROOT / 'LICENSE', folder / 'LICENSE.txt')
    (folder / '.nojekyll').touch()
    (folder / 'images').mkdir()
    images = ['queue-dark', 'queue-light'] + [
        f'{lang}-{view}' for lang in HOMES for view in ('add', 'batch', 'format')]
    for image in images:
        name = f'{image}.png'
        shutil.copyfile(ROOT / 'docs/images' / name, folder / 'images' / name)

    for lang, home in HOMES.items():
        alt = 'pl' if lang == 'en' else 'en'
        values = {k: html.escape(v) for k, v in json.loads((SITE / f'{lang}.json').read_text()).items()}
        values.update(lang=lang, home=home, altlang=alt, other=HOMES[alt], version=VERSION,
                      guide='guide.html' if lang == 'en' else 'guide-pl.html', code=alt.upper(),
                      langname='Polski' if alt == 'pl' else 'English')
        values['content'] = template('home.html', values)
        (folder / home).write_text(template('layout.html', values))
        for source, output in GUIDES.items():
            if source.startswith('pl/') != (lang == 'pl'):
                continue
            doc = dict(values, content=guide(source), title=('CLI' if source == 'cli.md' else values['manual'])
                       + ' · EwP Media Queue')
            if source != 'cli.md':
                doc['other'] = 'guide-pl.html' if lang == 'en' else 'guide.html'
            (folder / output).write_text(template('layout.html', doc))

    for path in folder.glob('*.html'):
        page = path.read_text()
        if '{{' in page:
            raise ValueError(f'Unresolved template in {path.name}')
        for link in re.findall(r'(?:href|src)="([^"]+)"', page):
            parsed = urlsplit(link)
            if parsed.scheme == 'https':
                continue
            target = (folder / parsed.path).resolve() if parsed.path else path
            if parsed.scheme or parsed.netloc or not target.is_relative_to(folder) or not target.is_file():
                raise ValueError(f'Invalid local link in {path.name}: {link}')
            if parsed.fragment and f'id="{unquote(parsed.fragment)}"' not in target.read_text():
                raise ValueError(f'Missing anchor in {path.name}: {link}')


if __name__ == '__main__':
    OUTPUT.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUTPUT.parent) as temp:
        staging = Path(temp).resolve() / 'pages'
        staging.mkdir()
        render(staging)
        if OUTPUT.exists():
            if OUTPUT.is_symlink() or not (OUTPUT / '.nojekyll').is_file():
                raise ValueError('Refusing to overwrite an unrecognized output directory')
            OUTPUT.rename(staging.parent / 'previous')
        staging.rename(OUTPUT)
    print(f'Built EN/PL preview at {OUTPUT / "index.html"}')
