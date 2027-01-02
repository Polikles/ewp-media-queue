"""Build the public EN/PL site locally. Never publish or copy the checkout."""
import argparse
import hashlib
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
PACKAGE_NAME = f'ewp-media-queue-{VERSION}-win64-app-7zip.zip'
GUIDES = {'guide.md': 'guide.html', 'pl/guide.md': 'guide-pl.html', 'cli.md': 'cli.html'}
HOMES = {'en': 'index.html', 'pl': 'pl.html'}


def template(name, values):
    return re.sub(r'{{(\w+)}}', lambda m: values[m[1]], (SITE / name).read_text())


REPOSITORY = 'https://github.com/Polikles/ewp-media-queue'
# The next development build may have a different version from the public ZIP.
RELEASE = json.loads((SITE / 'release.json').read_text())
if not re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', RELEASE['version']) or not re.fullmatch(r'[a-f0-9]{64}', RELEASE['sha256']):
    raise ValueError('Invalid published version or SHA-256 in site/release.json')
PUBLISHED_NAME = f"ewp-media-queue-{RELEASE['version']}-win64-app-7zip.zip"
RELEASE_URL = f"{REPOSITORY}/releases/tag/ewp-v{RELEASE['version']}"
DOWNLOAD_URL = f"{REPOSITORY}/releases/download/ewp-v{RELEASE['version']}/{PUBLISHED_NAME}"


def bind_short_words(text, lang):
    # A final space in a text token can precede a link, strong text or inline code.
    letters = 'aAiIoOuUwWzZ' if lang == 'pl' else 'aAI'
    return re.sub(rf'(?<![\w./-])([{letters}]) +', lambda m: m[1] + '\u00a0', text)


def paired(key, current, other, lang, alt):
    """Both translations size one CSS grid cell. Only the active one is exposed."""
    def label(value, active):
        value = html.escape(bind_short_words(value, lang if active else alt))
        if key == 'open':
            exe = '01 - Start EwP Media Queue.exe'
            return value.replace(exe, f'<strong>{exe}</strong>')
        if active and key in ('pipeline', 'upstream'):
            title, url = {
                'pipeline': ('EwP Transcripts', 'https://polikles.github.io/ewp-transcripts/'
                             + ('pl/' if lang == 'pl' else '')),
                'upstream': ('ErrorFlynn/ytdlp-interface', 'https://github.com/ErrorFlynn/ytdlp-interface'),
            }[key]
            if title not in value:
                raise ValueError(f'Missing project name in {key}')
            value = value.replace(title, f'<a href="{url}">{title}</a>')
        return value

    return (f'<span class="fit"><span>{label(current, True)}</span>'
            f'<span lang="{alt}" aria-hidden="true">{label(other, False)}</span></span>')


def guide(source, package, copy, checksum):
    text = (ROOT / 'docs' / source).read_text()
    if source != 'cli.md':
        for required in (f']({DOWNLOAD_URL})', f']({RELEASE_URL})', RELEASE['sha256'], f'`{PUBLISHED_NAME}`'):
            if text.count(required) != 1:
                raise ValueError(f'Check release details in {source}: {required}')
        if package:
            # Override only the asset link. Keep the release notes on GitHub.
            text = re.sub(r'\[[^\]]+\](?=\(' + re.escape(DOWNLOAD_URL) + r'\))',
                          lambda _: f"[{copy['localZip']}]", text)
            text = text.replace(f'`{PUBLISHED_NAME}`', f'`{package.name}`')
            text = text.replace(RELEASE['sha256'], checksum)
    md = MarkdownIt('commonmark', {'html': False}).enable('table')
    tokens = md.parse(text)
    lang = 'pl' if source.startswith('pl/') else 'en'
    for i, token in enumerate(tokens):
        if token.type == 'heading_open':
            label = tokens[i + 1].content.strip().lower()
            token.attrSet('id', re.sub(r'[^\w -]', '', label).replace(' ', '-'))
        for child in token.children or ():
            if child.type == 'text':
                child.content = bind_short_words(child.content, lang)
            if child.type not in ('image', 'link_open'):
                continue
            key = 'src' if child.type == 'image' else 'href'
            link = child.attrGet(key)
            if package and link == DOWNLOAD_URL:
                child.attrSet('href', '../' + package.name)
                child.attrSet('download', package.name)
                continue
            if link.startswith(('#', 'https://')):
                continue
            target, _, anchor = link.partition('#')
            path = ((ROOT / 'docs' / source).parent / target).resolve().relative_to(ROOT / 'docs').as_posix()
            child.attrSet(key, GUIDES.get(path, path) + ('#' + anchor if anchor else ''))
    kind = 'cli' if source == 'cli.md' else 'guide'
    return f'<article class="wrap prose {kind}">' + md.renderer.render(tokens, md.options, {}) + '</article>'


def render(folder, package=None):
    for source in [SITE / 'theme.js', SITE / 'style.css', APP / 'brand/media-queue.svg',
                   APP / 'fonts/Montserrat-Variable.ttf', APP / 'fonts/OFL.txt']:
        shutil.copyfile(source, folder / source.name)
    # Give plain-text notices an encoding marker for file URLs and servers
    # that send text/plain without a charset. Preserve the original line endings.
    for name in ('CREDITS.txt', 'LICENSE-ASSETS.txt'):
        notice = (APP / 'brand' / name).read_bytes().decode('utf-8-sig')
        (folder / name).write_bytes(notice.encode('utf-8-sig'))
    shutil.copyfile(ROOT / 'LICENSE', folder / 'LICENSE.txt')
    (folder / '.nojekyll').touch()
    (folder / 'images').mkdir()
    images = ['queue-dark', 'queue-light'] + [
        f'{lang}-{view}' for lang in HOMES for view in ('add', 'batch', 'format')]
    for image in images:
        name = f'{image}.png'
        shutil.copyfile(ROOT / 'docs/images' / name, folder / 'images' / name)

    translations = {lang: json.loads((SITE / f'{lang}.json').read_text()) for lang in HOMES}
    if translations['pl'].keys() != translations['en'].keys():
        raise ValueError('Translation keys do not match')
    if package and (package.name != PACKAGE_NAME or package.is_symlink() or not package.is_file()):
        raise ValueError(f'Expected the App + 7-Zip release: {PACKAGE_NAME}')
    checksum = RELEASE['sha256']
    if package:
        with package.open('rb') as stream:
            checksum = hashlib.file_digest(stream, 'sha256').hexdigest()
    for lang, home in HOMES.items():
        alt = 'pl' if lang == 'en' else 'en'
        copy = translations[lang]
        values = {k: html.escape(v) for k, v in copy.items()}
        values.update({'fit_' + k: paired(k, v, translations[alt][k], lang, alt) for k, v in copy.items()})
        for label in ('brand', 'art', 'credits'):
            values['alt_' + label] = html.escape(translations[alt][label])
        values['repository'] = REPOSITORY
        values['filename'] = package.name if package else PUBLISHED_NAME
        values['release_link'] = RELEASE_URL
        values['package_link'] = ('../' + package.name) if package else DOWNLOAD_URL
        values['download_attr'] = f' download="{package.name}"' if package else ''
        values['fit_get'] = values['fit_localZip'] if package else values['fit_downloadZip']
        values['checksum'] = checksum
        values.update(lang=lang, home=home, altlang=alt, other=HOMES[alt],
                      version=VERSION if package else RELEASE['version'],
                      guide='guide.html' if lang == 'en' else 'guide-pl.html', code=alt.upper(),
                      langname='Polski' if alt == 'pl' else 'English')
        values['content'] = template('home.html', values)
        (folder / home).write_text(template('layout.html', values))
        for source, output in GUIDES.items():
            if source.startswith('pl/') != (lang == 'pl'):
                continue
            doc = dict(values, content=guide(source, package, copy, checksum), title=('CLI' if source == 'cli.md' else values['manual'])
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
            # The completed site moves from staging to OUTPUT beside the local ZIP.
            if package and link == '../' + PACKAGE_NAME and (OUTPUT / link).resolve() == package.resolve():
                continue
            if parsed.scheme == 'https':
                continue
            target = (folder / parsed.path).resolve() if parsed.path else path
            if parsed.scheme or parsed.netloc or not target.is_relative_to(folder) or not target.is_file():
                raise ValueError(f'Invalid local link in {path.name}: {link}')
            if parsed.fragment and f'id="{unquote(parsed.fragment)}"' not in target.read_text():
                raise ValueError(f'Missing anchor in {path.name}: {link}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local-package', action='store_true',
                        help='Link the home pages and guides to the adjacent local App + 7-Zip ZIP. Never deploy this preview.')
    local = parser.parse_args().local_package
    package = OUTPUT.parent / PACKAGE_NAME if local else None
    if package and (package.is_symlink() or not package.is_file()):
        parser.error(f'Build the portable ZIP first: {package.name}')
    OUTPUT.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUTPUT.parent) as temp:
        staging = Path(temp).resolve() / 'pages'
        staging.mkdir()
        render(staging, package)
        if OUTPUT.exists():
            if OUTPUT.is_symlink() or not (OUTPUT / '.nojekyll').is_file():
                raise ValueError('Refusing to overwrite an unrecognized output directory')
            OUTPUT.rename(staging.parent / 'previous')
        staging.rename(OUTPUT)
    print(f'Built EN/PL preview at {OUTPUT / "index.html"}')
