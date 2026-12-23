"""Observe a disposable Windows GUI process and local HTTP requests. No packet capture."""

import argparse
import ctypes as c
from ctypes import wintypes as w
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import ipaddress
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import threading
import time


class MediaHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_GET(self):
        self.server.requests.append(self.path)
        if self.path.startswith('/status-'):
            self.send_error(int(self.path[8:11]))
        else:
            super().do_GET()


user = c.WinDLL('user32')
table = c.WinDLL('iphlpapi').GetExtendedTcpTable
table.argtypes = [c.c_void_p, c.POINTER(w.DWORD), w.BOOL, w.ULONG, c.c_int, w.ULONG]
callback = c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
user.GetWindowThreadProcessId.argtypes = [w.HWND, c.POINTER(w.DWORD)]
user.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]


class Entry(c.Structure):
    _fields_ = [('size', w.DWORD), ('usage', w.DWORD), ('pid', w.DWORD),
                ('heap', c.c_size_t), ('module', w.DWORD), ('threads', w.DWORD),
                ('parent', w.DWORD), ('priority', w.LONG), ('flags', w.DWORD),
                ('image', w.WCHAR * 260)]


kernel = c.WinDLL('kernel32', use_last_error=True)
kernel.CreateToolhelp32Snapshot.restype = w.HANDLE
kernel.CloseHandle.argtypes = [w.HANDLE]
for method in (kernel.Process32FirstW, kernel.Process32NextW):
    method.argtypes = [w.HANDLE, c.POINTER(Entry)]


def descendants(pid):
    # Keep only numeric parent relationships in memory for the current sample.
    snapshot = kernel.CreateToolhelp32Snapshot(2, 0)
    if snapshot == c.c_void_p(-1).value:
        raise c.WinError(c.get_last_error())
    parents = {}
    try:
        row = Entry()
        row.size = c.sizeof(row)
        if not kernel.Process32FirstW(snapshot, c.byref(row)):
            raise c.WinError(c.get_last_error())
        while True:
            parents[row.pid] = row.parent
            if not kernel.Process32NextW(snapshot, c.byref(row)):
                break
    finally:
        kernel.CloseHandle(snapshot)
    family = {pid}
    while True:
        children = {child for child, parent in parents.items() if parent in family}
        if children.issubset(family):
            return family
        family.update(children)


def ports(pid):
    # TCP_TABLE_OWNER_PID_ALL. Discard addresses and all unrelated process data.
    related = descendants(pid)
    for family, stride, addr, size, port in [(2, 24, 12, 4, 16), (23, 56, 24, 16, 44)]:
        length = w.DWORD(65536)
        for _ in range(3):
            data = c.create_string_buffer(length.value)
            status = table(data, c.byref(length), False, family, 5, 0)
            if status != 122:
                break
        if status:
            raise OSError(status, 'Unable to sample Windows TCP connections')
        for i in range(struct.unpack_from('<I', data)[0]):
            offset = 4 + stride * i
            owner = struct.unpack_from('<I', data, offset + stride - 4)[0]
            if owner in related:
                target = ipaddress.ip_address(data[offset + addr:offset + addr + size])
                number = struct.unpack_from('!H', data, offset + port)[0]
                if number:
                    yield ('gui' if owner == pid else 'child',
                           'loopback' if target.is_loopback else 'external', number)


def close(app):
    @callback
    def visit(hwnd, _):
        pid = w.DWORD()
        user.GetWindowThreadProcessId(hwnd, c.byref(pid))
        if pid.value == app.pid and user.IsWindowVisible(hwnd):
            title = c.create_unicode_buffer(256)
            user.GetWindowTextW(w.HWND(hwnd), title, len(title))
            if title.value.startswith('EwP Media Queue v'):
                user.PostMessageW(hwnd, 0x10, 0, 0)
                return False
        return True

    user.EnumWindows(visit, 0)
    try:
        result = app.wait(10)
        assert result == 0, result
    except subprocess.TimeoutExpired:
        app.terminate()
        app.wait(5)
        raise


def check(root, server, observe):
    origin = f'http://127.0.0.1:{server.server_port}'
    gui = root / '01 - Start EwP Media Queue.exe'
    conf = root / 'ewp-media-queue.json'
    env = dict(os.environ, HOME=str(root), APPDATA=str(root), XDG_CONFIG_HOME=str(root))

    def phase(label, links=(), duration=4):
        server.requests.clear()
        app = subprocess.Popen([gui, *links[:1]], cwd=root, env=env)
        seen = set()
        try:
            start = time.monotonic()
            remaining = list(links[1:])
            while time.monotonic() - start < duration:
                if app.poll() is not None:
                    raise RuntimeError('Test GUI exited early')
                seen.update(ports(app.pid))
                if remaining and time.monotonic() - start > 1.5:
                    subprocess.run([gui, remaining.pop(0)], cwd=root, env=env, timeout=8, check=True)
                time.sleep(.025)
        finally:
            close(app)
        print(label, 'TCP', sorted(seen), 'HTTP GET', server.requests, flush=True)
        return seen

    phase('default startup')
    settings = json.loads(conf.read_text(encoding='utf-8-sig'))
    assert settings['check_yt_dlp_on_startup']
    settings.update(check_yt_dlp_on_startup=False, cb_add_on_focus=False,
                    cb_save_errors=True, outpath=str(root))
    legacy = root / 'ytdlp-interface.json'
    settings['github_token'] = 'SYNTHETIC_IGNORED_FIELD'
    original = json.dumps(settings).encode('utf-8')
    if observe:
        conf.write_bytes(original)
    else:
        conf.rename(legacy)
        legacy.write_bytes(original)
    idle = phase('startup check disabled')
    if not observe:
        assert 'github_token' not in json.loads(conf.read_text(encoding='utf-8-sig'))
        assert legacy.read_bytes() == original
        print('Legacy settings preserved and synthetic token excluded', flush=True)
    urls = [origin + '/lesson.mp4'] + [origin + f'/status-{code}.mp4' for code in (401, 403, 404, 410, 429)]
    during = phase('inspection', urls, duration=16)
    requests = list(server.requests)
    restored = phase('restored queue', duration=5)
    jobs = {}
    for file in (root / 'unfinished_qitems').glob('*.json'):
        job = json.loads(file.read_text(encoding='utf-8-sig'))
        columns = job['data']['columns']
        jobs[job['url']] = (columns['status'], columns['title'])
    for url in urls:
        print(url[len(origin):], jobs.get(url), flush=True)
    if observe:
        return
    assert not idle and not restored, (idle, restored)
    assert all(role == 'child' and scope == 'loopback' and port == server.server_port
               for role, scope, port in during), during
    assert not server.requests and not any('favicon' in path for path in requests)
    assert '/lesson.mp4' in requests and jobs[urls[0]][0] == 'queued'
    for url, prefix in zip(urls[1:], ['Sign-in required', 'Access denied', 'Unavailable',
                                     'Unavailable', 'Rate limited']):
        state, title = jobs[url]
        assert state == 'error' and title.startswith(prefix), (state, title)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', type=Path)
    parser.add_argument('--observe', action='store_true', help='Report an older build without assertions on results')
    args = parser.parse_args()
    # A portable first start can migrate roaming settings. Do not touch a real profile.
    roaming = c.create_unicode_buffer(32768)
    if c.windll.shell32.SHGetFolderPathW(None, 0x1a, None, 0, roaming) != 0 or not roaming.value:
        parser.error('Cannot identify the Windows roaming profile')
    if (Path(roaming.value) / 'ewp-media-queue.json').exists():
        parser.error('Use a clean Windows profile without EwP Media Queue roaming settings')
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        for name in ['01 - Start EwP Media Queue.exe', 'yt-dlp.exe', 'deno.exe', 'ffmpeg.exe', 'ffprobe.exe', '7z.dll']:
            shutil.copyfile(args.runtime / name, root / name)
        files = root / 'source'
        files.mkdir()
        subprocess.run([root / 'ffmpeg.exe', '-nostdin', '-v', 'error', '-f', 'lavfi',
                        '-i', 'color=blue:s=320x240:r=15', '-t', '1', str(files / 'lesson.mp4')], check=True)
        with ThreadingHTTPServer(('127.0.0.1', 0), partial(MediaHandler, directory=files)) as server:
            server.requests = []
            threading.Thread(target=server.serve_forever, daemon=True).start()
            try:
                check(root, server, args.observe)
            finally:
                server.shutdown()


if __name__ == '__main__':
    main()
