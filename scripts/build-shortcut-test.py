"""Cross-compile the Windows Shell link, OLE drop and tool replacement checks in WSL."""

import os
from pathlib import Path
import runpy
import subprocess
import tempfile


def build_test(name, source):
    root = Path(__file__).resolve().parents[1]
    build = runpy.run_path(str(root / 'scripts/build-wsl.py'))
    includes, libraries = build['windows_toolchain']()
    cache = Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'ytdlp-interface-wsl'
    cache.mkdir(parents=True, exist_ok=True)
    llvm = build['get_tool'](cache, 'llvm').parent
    target = root / 'dist' / name
    target.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        obj = Path(work) / 'test.obj'
        subprocess.run([llvm / 'clang', '--driver-mode=cl', '--target=x86_64-pc-windows-msvc',
                        '-fms-compatibility-version=19.44',
                        *(arg for path in includes for arg in ('-imsvc', path)),
                        '/nologo', '/c', '/std:c++latest', '/EHsc', '/utf-8', '/MT', '/O1',
                        '/DUNICODE', '/D_UNICODE', root / 'tests/windows' / source,
                        f'/Fo{obj}'], check=True)
        subprocess.run([llvm / 'lld-link', '/nologo', '/subsystem:console', '/entry:wmainCRTStartup',
                        '/Brepro', f'/out:{target}', *(f'/libpath:{p}' for p in libraries), obj,
                        'kernel32.lib', 'ole32.lib', 'uuid.lib', 'shell32.lib', 'user32.lib',
                        'oleaut32.lib', 'advapi32.lib'], check=True)


if __name__ == '__main__':
    build_test('shortcut-test.exe', 'desktop_shortcut.cpp')
    build_test('drop-test.exe', 'browser_drop.cpp')
    build_test('replacement-test.exe', 'tool_replacement.cpp')
