"""Exercise the packaged CLI against a disposable loopback HTTP server."""

from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading


class Handler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_GET(self):
        self.server.requests.append(self.path)
        if self.path.startswith('/status-'):
            self.send_error(int(self.path[8:11]))
        else:
            super().do_GET()


def check(app, root, server):
    cli = app / 'ewp-fetch.exe'

    def run(*args, expected=0):
        proc = subprocess.run([cli, *args], cwd=root, encoding='utf-8', errors='replace',
                              capture_output=True, timeout=90)
        assert proc.returncode == expected, (proc.returncode, proc.stdout, proc.stderr)
        return [json.loads(line) for line in proc.stdout.splitlines()]

    # Help must work from an unrelated directory without the engine or a GUI.
    alone = root / 'cli only'
    alone.mkdir()
    standalone = alone / cli.name
    shutil.copyfile(cli, standalone)
    initial_files = set(root.rglob('*'))
    version = subprocess.check_output([standalone, '--version'], cwd=root, text=True, timeout=5).strip()
    assert version
    help_text = None
    for option in ('--help', '-h'):
        help_run = subprocess.run([standalone, option], cwd=root, capture_output=True, timeout=5,
                                  encoding='utf-8', check=True)
        assert not help_run.stderr and help_run.stdout
        assert help_text is None or help_text == help_run.stdout
        help_text = help_run.stdout
        for term in (version, 'Usage:', '--output-dir DIR', '--batch-file FILE', '--completed-file FILE',
                     '--mode MODE', '--skip-duplicates', '--plan', '--version', '--help', '-h', 'video', 'wav', 'mp3', 'original',
                     'Examples:', 'JSON Lines', 'stderr', '0 success', '1 item', '2 invalid'):
            assert term in help_text, term
    for args in ([], ['--unknown'], ['--help', '--plan'], ['--mode', '-h']):
        bad = subprocess.run([standalone, *args], cwd=root, capture_output=True, timeout=5)
        assert bad.returncode == 2 and not bad.stdout and bad.stderr
    assert set(root.rglob('*')) == initial_files
    print('Standalone help, version and usage errors passed', flush=True)
    origin = f'http://127.0.0.1:{server.server_port}'
    first = origin + '/lesson-1.mp4?a=b,c&second=1#chapter'
    last = origin + '/lesson-2.mp4'
    batch = root / 'lista ćwiczeń.txt'
    out = root / 'result & audio Ł'
    batch.write_text(f'# disabled, {last}\n\n \t# note, invalid\n{first}, {last}\n',
                     encoding='utf-8-sig', newline='\r\n')
    rows = run('--batch-file', batch, '--plan', '--output-dir', out)
    assert [r['url'] for r in rows] == [first, last] and all(r['status'] == 'planned' for r in rows)
    assert run(first, '--plan')[0]['index'] == 1
    assert not out.exists()
    repeated = root / 'repeated.txt'
    repeated.write_text(f'{first}, {last}\n# comment\n{first}\n', encoding='utf-8')
    preview = run('--batch-file', repeated, '--skip-duplicates', '--plan')
    assert [r['status'] for r in preview] == ['planned', 'planned', 'skipped']
    assert preview[2]['index'] == 3 and preview[2]['reason'] == 'duplicate'
    bad_mix = root / 'bad-repeat.txt'
    bad_mix.write_text(f'{first}\n{first}\ninvalid', encoding='utf-8')
    assert not run('--batch-file', bad_mix, '--skip-duplicates', '--output-dir', out, expected=2)
    empty = root / 'empty.txt'
    empty.write_text('# none\n\n', encoding='utf-8')
    assert not run('--batch-file', empty, '--output-dir', out)
    for data in [b'\xff', b'https://x/a\0bad', f'{first}\nwrong'.encode(),
                 f'{first}\n{first}'.encode()]:
        bad = root / 'bad.txt'
        bad.write_bytes(data)
        assert not run('--batch-file', bad, '--output-dir', out, expected=2)
    for args in ([first, '--batch-file', batch], [first, '--mode', 'unknown'],
                 ['--batch-file', batch, '--completed-file', batch],
                 ['https://www.youtube.com/playlist?list=PLQueueTest']):
        assert not run(*args, '--output-dir', out, expected=2)
    assert not out.exists() and not server.requests
    print('Offline input checks passed', flush=True)

    def verify(row, suffix, codec):
        path = Path(row['path'])
        assert row['status'] == 'completed' and row['engine_exit'] == 0
        assert path.parent == out and path.suffix == suffix and path.is_file(), row
        raw = subprocess.check_output([app / 'ffprobe.exe', '-v', 'error', '-show_entries',
                                       'stream=codec_name', '-of', 'json', path])
        assert codec in {stream['codec_name'] for stream in json.loads(raw)['streams']}, row

    opts = ['--batch-file', batch, '--output-dir', out, '--mode', 'wav', '--completed-file', root / 'wav-done.txt']
    (root / 'wav-done.txt').write_text('# completed downloads', encoding='utf-8')
    with_repeat = run('--batch-file', repeated, '--skip-duplicates', *opts[2:])
    assert with_repeat[2]['status'] == 'skipped' and with_repeat[2]['reason'] == 'duplicate'
    rows = with_repeat[:2]
    assert [r['index'] for r in rows] == [1, 2]
    for row in rows:
        verify(row, '.wav', 'pcm_s16le')
    assert all('/lesson-' in p for p in server.requests)
    saved = (root / 'wav-done.txt').read_text(encoding='utf-8').splitlines()
    assert saved == ['# completed downloads', first, last], saved
    before = server.requests.copy()
    assert [r['status'] for r in run(*opts)] == ['skipped', 'skipped']
    assert [r['status'] for r in run(*opts, '--plan')] == ['skipped', 'skipped']
    assert server.requests == before
    print('WAV batch and offline repeat passed', flush=True)
    (root / 'extra').mkdir()
    shutil.copyfile(root / 'lesson-1.mp4', root / 'extra/lesson-1.mp4')
    batch.write_text(f'{first}\n{origin}/extra/lesson-1.mp4\n', encoding='utf-8')
    a, b = run(*opts)
    assert a['status'] == 'skipped' and b['path'] != rows[0]['path']
    verify(b, '.wav', 'pcm_s16le')
    print('Distinct paths for same-name URLs passed', flush=True)
    for mode, suffix, codec in [('video', '.mp4', 'h264'), ('original', '.m4a', 'aac'), ('mp3', '.mp3', 'mp3')]:
        row, = run(first, '--mode', mode, '--output-dir', out)
        verify(row, suffix, codec)
        print(mode, 'passed', flush=True)

    batch.write_text(f'{origin}/missing.mp4\n{last}\n', encoding='utf-8')
    log = root / 'video-done.txt'
    fail, ok = run('--batch-file', batch, '--output-dir', out, '--completed-file', log, expected=1)
    assert log.read_text(encoding='utf-8').splitlines() == [last]
    assert fail['status'] == 'failed' and fail['engine_exit'] != 0 and 'path' not in fail
    verify(ok, '.mp4', 'h264')
    assert fail['error_kind'] == 'unavailable'
    print('Continued after HTTP 404', flush=True)
    cases = {401: 'sign_in_required', 403: 'access_denied', 404: 'unavailable',
             410: 'unavailable', 429: 'rate_limited'}
    batch.write_text(''.join(f'{origin}/status-{code}.mp4\n' for code in cases), encoding='utf-8')
    result = subprocess.run([cli, '--batch-file', batch, '--output-dir', out], cwd=root,
                            encoding='utf-8', capture_output=True, timeout=90)
    assert result.returncode == 1, result
    records = [json.loads(line) for line in result.stdout.splitlines()]
    assert [row['error_kind'] for row in records] == list(cases.values()), (records, result.stderr)
    assert all(row['status'] == 'failed' and row['engine_exit'] and 'path' not in row for row in records)
    for code in cases:
        assert f'HTTP Error {code}' in result.stderr, result.stderr
    print('All HTTP diagnostics and CLI checks passed', flush=True)


def main():
    app = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        source = root / 'lesson-1.mp4'
        subprocess.run([app / 'ffmpeg.exe', '-nostdin', '-v', 'error', '-f', 'lavfi', '-i',
                        'color=blue:s=320x240:r=15', '-f', 'lavfi', '-i', 'sine=frequency=440',
                        '-t', '1', '-c:v', 'libx264', '-c:a', 'aac', source], check=True)
        shutil.copyfile(source, root / 'lesson-2.mp4')
        with ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=root)) as server:
            server.requests = []
            threading.Thread(target=server.serve_forever, daemon=True).start()
            try:
                check(app, root, server)
            finally:
                server.shutdown()


if __name__ == '__main__':
    main()
