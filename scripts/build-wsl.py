"""Build the Windows x64 GUI and CLI with Linux-native tools in WSL."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import fcntl
import hashlib
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile
from urllib.request import urlopen
from xml.etree import ElementTree

from portable_sources import unpack_build_inputs
from ui_icons import render_icons


REPO = Path(__file__).resolve().parents[1]
TOOLS = {
    'llvm': (
        'mstorsjo/llvm-mingw', '20261202', 'llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64.tar.xz',
        'a6e2251b0e80035795726afe6b8f5be7c095826ff28434188ce18c4b82f0802b',
        'llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64/bin/clang',
    ),
    'cmake': (
        'Kitware/CMake', 'v4.5.1', 'cmake-4.5.1-linux-x86_64.tar.gz',
        '83b71181fb62b4fe8f26067a9321448572e7a43bd04ff6c7f54a24c33698f16d',
        'cmake-4.5.1-linux-x86_64/bin/cmake',
    ),
    '7zip': (
        'ip7z/7zip', '26.06', '7z2606-linux-x64.tar.xz',
        '2b539cf067b2ad48e1baa5093dbaa8818b73542d1222a0ffde9dc5f2922ea62e', '7zz',
    ),
}


def get_tool(cache, name):
    repository, tag, asset, expected, executable = TOOLS[name]
    location = cache / f'{name}-{tag}'
    program = location / executable
    if program.is_file():
        return program

    print(f'Downloading {asset}', flush=True)
    with tempfile.TemporaryDirectory(dir=cache) as temporary:
        temporary = Path(temporary)
        archive = temporary / asset
        url = f'https://github.com/{repository}/releases/download/{tag}/{asset}'
        with urlopen(url, timeout=60) as response, archive.open('wb') as output:
            shutil.copyfileobj(response, output)
        with archive.open('rb') as source:
            if hashlib.file_digest(source, 'sha256').hexdigest() != expected:
                raise ValueError(f'Checksum mismatch: {asset}')
        extracted = temporary / 'extracted'
        with tarfile.open(archive) as package:
            package.extractall(extracted, filter='data')
        if not (extracted / executable).is_file():
            raise ValueError(f'The archive does not contain {executable}')
        extracted.rename(location)
    return program


def version_key(path):
    return tuple(int(part) for part in path.name.split('.'))


def windows_toolchain():
    msvc = os.environ.get('MSVC_ROOT')
    kits = os.environ.get('WINDOWS_SDK_ROOT')
    if not msvc or not kits:
        drive = Path(subprocess.check_output(['wslpath', '-u', 'C:\\'], text=True).strip())
        if not msvc:
            candidates = []
            for directory in ('Program Files', 'Program Files (x86)'):
                studio = drive / directory / 'Microsoft Visual Studio'
                candidates.extend(path for path in studio.glob('*/*/VC/Tools/MSVC/*')
                                  if (path / 'atlmfc/include/atlbase.h').is_file())
            msvc = max(candidates, key=version_key, default=None)
        if not kits:
            kits = drive / 'Program Files (x86)/Windows Kits/10'
    if not msvc or not (Path(msvc) / 'atlmfc/include/atlbase.h').is_file():
        raise ValueError('MSVC with x64 ATL is required. Set MSVC_ROOT to its WSL path.')

    kits = Path(kits)
    sdk_version = os.environ.get('WINDOWS_SDK_VERSION')
    if not sdk_version:
        candidates = [version for version in (kits / 'Include').glob('10.*')
                      if (kits / 'Lib' / version.name / 'um/x64').is_dir()]
        latest = max(candidates, key=version_key, default=None)
        sdk_version = latest.name if latest else None
    if not sdk_version:
        raise ValueError('Windows SDK 10 with x64 libraries is required. Set WINDOWS_SDK_ROOT.')

    msvc = Path(msvc)
    sdk = kits / 'Include' / sdk_version
    lib = kits / 'Lib' / sdk_version
    includes = [msvc / 'include', msvc / 'atlmfc/include', *(sdk / name for name in ('ucrt', 'shared', 'um', 'winrt'))]
    libraries = [msvc / 'lib/x64', msvc / 'atlmfc/lib/x64', lib / 'um/x64', lib / 'ucrt/x64']
    for path in includes + libraries:
        if not path.is_dir():
            raise ValueError(f'Missing Windows toolchain directory: {path}')
    print(f'MSVC {msvc.name}, Windows SDK {sdk_version}', flush=True)
    return includes, libraries


def project_sources(project):
    tree = ElementTree.parse(project)
    return [(project.parent / element.attrib['Include'].replace('\\', '/')).resolve()
            for element in tree.findall('.//{*}ClCompile') if 'Include' in element.attrib]


def compile_sources(work, clang, project, deps, jobs):
    nana = deps / 'nana'
    bit7z = deps / 'bit7z-4.1.0'
    png = deps / 'libpng/packages/libpng.static.1.6.37/build/native/png'
    zlib = deps / 'libpng/packages/zlib.static.1.2.5/build/native'
    groups = [
        ('app', project_sources(project / 'ytdlp-interface.vcxproj'), ['/D_CONSOLE', '/DBIT7Z_USE_NATIVE_STRING'],
         [nana / 'include', bit7z / 'include']),
        ('nana', project_sources(nana / 'build/vc2022/nana.vcxproj'), ['/D_LIB'],
         [nana / 'include', nana / 'extrlib', png, zlib / 'include']),
        ('bit7z', sorted((bit7z / 'src').rglob('*.cpp')),
         ['/D_WINDOWS', '/DWIN32_LEAN_AND_MEAN', '/DNOMINMAX', '/DBIT7Z_USE_NATIVE_STRING'],
         [bit7z / 'include', bit7z / 'include/bit7z', bit7z / 'src', deps / '7zip/CPP']),
        ('png', sorted(png.glob('*.c')), [], [png, zlib / 'include']),
        ('zlib', sorted((zlib / 'src').glob('*.c')), [], [zlib / 'include', zlib / 'src']),
    ]
    commands = []
    objects = []
    for group, files, flags, includes in groups:
        if not files:
            raise ValueError(f'No sources found for {group}')
        folder = work / 'objects' / group
        folder.mkdir(parents=True)
        print(f'{group}: {len(files)} translation units', flush=True)
        for index, source in enumerate(files):
            obj = folder / f'{index:03d}-{source.stem}.obj'
            if source.suffix == '.c':
                language = ['/TC', '/std:c17']
            else:
                language = ['/TP', '/EHsc', '/std:c++17' if group == 'bit7z' else '/std:c++latest']
            command = [str(clang), '/c', '/nologo', '/W0', '/utf-8', '/MT', '/O1',
                       '/DNDEBUG', '/DUNICODE', '/D_UNICODE', '/D_CRT_SECURE_NO_WARNINGS',
                       *flags, *language, *(f'/I{path}' for path in includes), str(source), f'/Fo{obj}']
            commands.append(command)
            objects.append(str(obj))

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        results = pool.map(lambda command: subprocess.run(command, capture_output=True, text=True, errors='replace'), commands)
        failed = False
        for result in results:
            if result.returncode:
                failed = True
                print(result.stdout + result.stderr, file=sys.stderr, end='')
    if failed:
        raise ValueError('C or C++ compilation failed')
    return objects


def compile_jpeg(work, cmake, clang, llvm, deps, jobs):
    toolchain = work / 'windows-msvc.cmake'
    settings = {
        'CMAKE_SYSTEM_NAME': 'Windows', 'CMAKE_SYSTEM_PROCESSOR': 'AMD64',
        'CMAKE_C_COMPILER': clang, 'CMAKE_CXX_COMPILER': clang,
        'CMAKE_LINKER': llvm / 'lld-link', 'CMAKE_AR': llvm / 'llvm-lib',
        'CMAKE_RC_COMPILER': llvm / 'llvm-rc', 'CMAKE_TRY_COMPILE_TARGET_TYPE': 'STATIC_LIBRARY',
    }
    toolchain.write_text(''.join(f'set({key} "{value}")\n' for key, value in settings.items()))
    build = work / 'jpeg-build'
    subprocess.run([cmake, '-S', deps / 'libjpeg-turbo-3.1.2', '-B', build, '-G', 'Unix Makefiles',
                    f'-DCMAKE_TOOLCHAIN_FILE={toolchain}', f'-DCMAKE_INSTALL_PREFIX={work / "jpeg-install"}',
                    '-DCMAKE_BUILD_TYPE=Release', '-DENABLE_SHARED=OFF', '-DWITH_CRT_DLL=OFF',
                    '-DWITH_SIMD=OFF', '-DWITH_TOOLS=OFF', '-DWITH_TESTS=OFF', '-DWITH_TURBOJPEG=OFF'], check=True)
    subprocess.run([cmake, '--build', build, '--target', 'jpeg-static', '--parallel', str(jobs)], check=True)
    return build / 'jpeg-static.lib'


def build(args):
    includes, libraries = windows_toolchain()
    cache = Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'ytdlp-interface-wsl'
    cache.mkdir(parents=True, exist_ok=True)
    with (cache / 'tools.lock').open('w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        llvm = get_tool(cache, 'llvm').parent
        cmake = get_tool(cache, 'cmake')
        extract = get_tool(cache, '7zip')

    # Keep compiler and dependency output on the Linux filesystem.
    with tempfile.TemporaryDirectory(prefix='build-', dir=cache) as temporary:
        work = Path(temporary)
        project = work / 'ytdlp-interface'
        deps = work / 'deps'
        shutil.copytree(REPO / 'ytdlp-interface', project)
        unpack_build_inputs(extract, deps)
        for header in ('control_marks.hpp', 'ui_language.hpp', 'queue_font.hpp'):
            shutil.copyfile(project / header, deps / 'nana/source/gui/widgets' / header)
        for name, file in [('spinbox', 'gui/widgets/spinbox.cpp'),
                           ('combox', 'gui/widgets/combox.cpp'), ('checkbox', 'gui/widgets/checkbox.cpp'),
                           ('menu', 'gui/widgets/menu.cpp'), ('listbox', 'gui/widgets/listbox.cpp'),
                           ('clang', 'gui/timer.cpp'), ('buttons', 'gui/widgets/button.cpp'),
                           ('font', 'detail/platform_abstraction.cpp')]:
            source = deps / 'nana/source' / file
            source.write_bytes(source.read_bytes().replace(b'\r\n', b'\n'))
            subprocess.run(['patch', '--batch', '-p1', '-i', REPO / f'scripts/nana-{name}.patch'],
                           cwd=deps, check=True)

        clang = work / 'clang-cl'
        compiler = [str(llvm / 'clang'), '--driver-mode=cl', '--target=x86_64-pc-windows-msvc',
                    '-fms-compatibility-version=19.44']
        for path in includes:
            compiler.extend(['-imsvc', str(path)])
        clang.write_text(f'#!/bin/sh\nexec {shlex.join(compiler)} "$@"\n')
        clang.chmod(0o700)
        os.environ.setdefault('SOURCE_DATE_EPOCH', subprocess.check_output(
            ['git', '-C', REPO, 'show', '-s', '--format=%ct', 'HEAD'], text=True).strip())

        # The console program shares the parser and resource version with the GUI.
        cli = work / 'ewp-fetch.exe'
        cli_obj, cli_res = work / 'fetch.obj', work / 'fetch.res'
        subprocess.run([clang, '/nologo', '/c', '/std:c++latest', '/EHsc', '/utf-8', '/MT', '/O1',
                        '/DNDEBUG', '/DUNICODE', '/D_UNICODE', project / 'fetch.cpp', f'/Fo{cli_obj}'], check=True)
        subprocess.run([llvm / 'llvm-rc', *(arg for path in [*includes, project] for arg in ('/I', path)),
                        '/D', 'NDEBUG', '/D', 'EWP_CLI', '/FO', cli_res, project / 'ytdlp-interface.rc'],
                       cwd=project, check=True)
        subprocess.run([llvm / 'lld-link', '/nologo', '/subsystem:console', '/entry:wmainCRTStartup',
                        '/Brepro', f'/out:{cli}', *(f'/libpath:{p}' for p in libraries),
                        cli_obj, cli_res, 'kernel32.lib'], check=True)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        cli_output = args.output.parent / cli.name
        with tempfile.NamedTemporaryFile(dir=cli_output.parent, delete=False) as staged:
            with cli.open('rb') as source:
                shutil.copyfileobj(source, staged)
        Path(staged.name).replace(cli_output)
        print(f'Built {cli_output}', flush=True)
        if args.cli_only:
            return

        render_icons(project)
        objects = compile_sources(work, clang, project, deps, args.jobs)
        jpeg = compile_jpeg(work, cmake, clang, llvm, deps, args.jobs)
        resource_script = work / 'ytdlp-interface.rc'
        resource = work / 'ytdlp-interface.res'
        # Embed the Win32 manifest without invoking Microsoft's mt.exe.
        resource_script.write_bytes((project / 'ytdlp-interface.rc').read_bytes() + b'\n1 24 "manifest.xml"\n')
        subprocess.run([llvm / 'llvm-rc', *(arg for path in [*includes, project] for arg in ('/I', path)),
                        '/D', 'NDEBUG', '/FO', resource, resource_script], cwd=project, check=True)
        executable = work / '01 - Start EwP Media Queue.exe'
        system_libraries = ('dwmapi wininet kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 ole32 '
                            'oleaut32 uuid odbc32 odbccp32 powrprof winhttp imm32 msimg32 uxtheme comctl32').split()
        subprocess.run([llvm / 'lld-link', '/nologo', '/subsystem:windows', '/entry:wWinMainCRTStartup',
                        '/manifest:no', '/Brepro', f'/out:{executable}', *(f'/libpath:{p}' for p in libraries),
                        *objects, resource, jpeg, *(f'{name}.lib' for name in system_libraries)], check=True)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as staged:
            with executable.open('rb') as source:
                shutil.copyfileobj(source, staged)
        plugin = Path('queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py')
        output_plugin = args.output.parent / plugin
        output_plugin.parent.mkdir(parents=True, exist_ok=True)
        if output_plugin.resolve() != (REPO / plugin).resolve():
            shutil.copyfile(REPO / plugin, output_plugin)
        Path(staged.name).replace(args.output)
        print(f'Built {args.output}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=REPO / 'dist/01 - Start EwP Media Queue.exe')
    parser.add_argument('--cli-only', action='store_true', help='Rebuild just ewp-fetch.exe')
    parser.add_argument('--jobs', type=int, default=min(4, os.cpu_count() or 1))
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    if sys.platform != 'linux' or os.uname().machine != 'x86_64':
        parser.error('This build requires x86-64 Linux under WSL')
    try:
        build(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'Build failed: {error}\n')


if __name__ == '__main__':
    main()
