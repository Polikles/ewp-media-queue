"""Offline fixtures for GitHub's nested FFmpeg source cache."""
from io import BytesIO
from pathlib import Path
import runpy
import sqlite3
import tarfile
import unittest

verify = runpy.run_path(str(Path(__file__).with_name('verify-ffmpeg-cache.py')))
stage = '50-test'
ref = 'a' * 40
recipe = f'SCRIPT_REPO="https://example.invalid/project"\nSCRIPT_COMMIT="{ref}"\n'
target = stage + '_' + verify['download_key'](recipe) + '.tar.xz'
alias = stage + '.tar.xz'


def archive(rows, mode='w'):
    stream = BytesIO()
    with tarfile.open(fileobj=stream, mode=mode) as tar:
        for name, value in rows:
            member = tarfile.TarInfo(name)
            if isinstance(value, bytes):
                member.size = len(value)
                tar.addfile(member, BytesIO(value))
            else:
                member.type = tarfile.SYMTYPE
                member.linkname = value
                tar.addfile(member)
    return stream.getvalue()


inner = archive([('./.git/HEAD', (ref + '\n').encode())], 'w:xz')


def scan(entries):
    data = archive([('.cache/downloads/' + name, body) for name, body in entries])
    with tarfile.open(fileobj=BytesIO(data), mode='r|') as tar:
        return verify['sources'](tar)


class CacheTests(unittest.TestCase):
    def test_links_in_both_orders(self):
        items = [(alias, target), (target, inner)]
        for order in (items, items[::-1]):
            row = scan(order)[stage]
            verify['check_stage'](stage, row, recipe, {'tags': {}})
            self.assertEqual(row['checked_by'], 'Git HEAD')
            self.assertEqual(row['sha256'], verify['digest'](inner))
            row['git_heads']['.git/HEAD'] = 'b' * 40
            with self.assertRaises(ValueError):
                verify['check_stage'](stage, row, recipe, {'tags': {}})

    def test_bad_cache_pairs(self):
        pairs = [(alias, target), (target, inner)]
        for bad in ([], pairs[:1], pairs[1:], pairs * 2, pairs + [(target, inner)],
                    [(alias, '../' + target)], [('other.tar.xz', target)], [('../' + target, inner)]):
            with self.assertRaises(ValueError):
                scan(bad)

    def test_changed_recipe(self):
        row = scan([(alias, target), (target, inner)])[stage]
        with self.assertRaisesRegex(ValueError, 'instruction key'):
            verify['check_stage'](stage, row, recipe.replace('project', 'other'), {'tags': {}})
        with self.assertRaises(ValueError):
            verify['download_key'](recipe + 'ffbuild_dockerdl() {\n    unknown operation\n}\n')

    def test_svn_mixed_revision(self):
        db = sqlite3.connect(':memory:')
        try:
            db.execute('CREATE TABLE nodes(revision INTEGER, op_depth INTEGER)')
            db.execute('INSERT INTO nodes VALUES (42,0)')
            self.assertEqual(verify['svn_revision'](db.serialize()), '42')
            db.execute('INSERT INTO nodes VALUES (43,0)')
            with self.assertRaises(ValueError):
                verify['svn_revision'](db.serialize())
        finally:
            db.close()


if __name__ == '__main__':
    unittest.main()
