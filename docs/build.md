# Build and package the fork

## Windows x64 from WSL

Run the following from the repository root in x86-64 Ubuntu WSL with Python 3.12 or later, Git, Make, and `patch`:

```bash
python3 scripts/build-wsl.py
```

The build reads MSVC x64 headers and libraries, including ATL, and the Windows SDK from an existing Windows installation. The tested versions are MSVC 14.44 and SDK 10.0.26100.0. It uses Linux-native Clang, LLD, CMake, and 7-Zip, which it downloads from pinned, checksum-verified releases into the WSL cache on first use. Compilation and linking run inside WSL. The build applies the Nana compatibility patch to an extracted copy of the bundled library.

The build produces `dist/ytdlp-interface.exe` and copies the local media extension to `dist/queue-tools/`. To test on Windows, copy both into a test folder with the portable release's `yt-dlp.exe`, `ffmpeg.exe`, `ffprobe.exe`, `deno.exe`, and `7z.dll`. The finished GUI runs on Windows without WSL. Use `--output` to set the executable path and `--jobs` to set the compilation concurrency.

The script detects a recent Visual Studio installation and Windows SDK on the Windows system drive. Use WSL paths in `MSVC_ROOT` and `WINDOWS_SDK_ROOT` for other installations. Set `WINDOWS_SDK_VERSION` to select an installed SDK version explicitly.

## Local portable test archive

Build first, then point the packaging script at a directory containing the Windows runtime files. Supply a trusted copy of each required tool. The script runs offline and uses the version defined in [version.h](../ytdlp-interface/version.h).

```bash
python3 scripts/package-portable.py /path/to/portable-runtime
```

The archive in `dist/` contains the GUI, the project license, the five named runtime files and the [media extension](../queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py). The GUI passes its own plugin directory to yt-dlp for original-first audio and language matching. The Windows yt-dlp executable loads the extension without a separate Python installation. Standalone CLI use is unchanged. The script checks the ZIP entries and CRCs and prints a SHA-256 digest. Extract it to a new writable folder for the [Windows smoke test](testing.md). The archive is intended for local tests. Review third-party redistribution requirements before publishing any bundled runtime.

## Dependencies

The bundled source archive includes a modified [Nana GUI library](https://github.com/cnjinhao/nana), [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo), libpng and [bit7z](https://github.com/rikyoz/bit7z). The application includes [JSON for Modern C++](https://github.com/nlohmann/json). The upstream Visual Studio projects remain in the tree. The WSL script is the tested build path for this fork.
