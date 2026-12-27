# Build and package the fork

## Windows x64 from WSL

Run the following from the repository root in x86-64 Ubuntu WSL with Python 3.12 or later, Git, Make, and `patch`:

```bash
python3 scripts/build-wsl.py
```

The build reads MSVC x64 headers and libraries, including ATL, and the Windows SDK from an existing Windows installation. The tested versions are MSVC 14.44 and SDK 10.0.26100.0. It uses Linux-native Clang, LLD, CMake, and 7-Zip, which it downloads from pinned, checksum-verified releases into the WSL cache on first use. Compilation and linking run inside WSL. The build patches a temporary Nana tree for compiler compatibility, fonts, menu layout, disabled labels, selectors, checkboxes and localized status rendering. It copies `control_marks.hpp`, `queue_font.hpp` and `ui_language.hpp` into that tree. Menu measurement and rendering share the same font. The original dependency archive stays intact.

The build produces `dist/01 - Start EwP Media Queue.exe` and `dist/ewp-fetch.exe` and copies the local media extension to `dist/queue-tools/`. To test on Windows, copy both executables and the extension into a test folder with the portable release's `yt-dlp.exe`, `ffmpeg.exe`, `ffprobe.exe`, `deno.exe`, and `7z.dll`. The finished GUI runs on Windows without WSL. Use `--output` to set the GUI path and `--jobs` to set the compilation concurrency. The CLI is written beside the GUI. `--cli-only` rebuilds just the console executable. Use the full build before packaging.

The script detects a recent Visual Studio installation and Windows SDK on the Windows system drive. Use WSL paths in `MSVC_ROOT` and `WINDOWS_SDK_ROOT` for other installations. Set `WINDOWS_SDK_VERSION` to select an installed SDK version explicitly.

## Local portable test archive

Build first, then point the packaging script at a directory containing the Windows runtime files. Supply a trusted copy of each required tool. The script runs offline and uses the version defined in [version.h](../ytdlp-interface/version.h).

```bash
python3 scripts/package-portable.py /path/to/portable-runtime
```

The `dist/ewp-media-queue-<version>-win64.zip` archive contains both executables, the English and Polish user guides with three dark-theme screenshots per language, the CLI reference, the project license, the Montserrat license, the EwP artwork credits and terms, the five named runtime files and the [media extension](../queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py). The GUI passes its own plugin directory to yt-dlp for original-first audio and language matching. The Windows yt-dlp executable loads the extension without a separate Python installation. The wrapper locates the adjacent engine. Raw yt-dlp remains available for advanced options. For the full archive the script reuses the builder’s cached Linux 7-Zip with standard ZIP Deflate at level 9. The Python Deflate fallback and the smaller upgrade use level 9 as well. Allow space for a temporary copy of the selected files. The script checks the ZIP entry list, reads every file back, compares the contents against the source with SHA-256 and prints an archive digest. Compression backends and timestamps can change that digest. Extract it to a new writable folder for the [Windows smoke test](testing.md). The archive is intended for local tests. Review third-party redistribution requirements before publishing any bundled runtime.

For a portable upgrade run `python3 scripts/package-portable.py --app-only` in WSL. The `-app-only.zip` contains the GUI, CLI, media extension, guides and notices. Extract it over a **copy** of a closed portable installation. The existing runtime, settings and queue remain in the copied folder. This archive needs an existing runtime.

## Windows artwork

The regular build reads the committed resources. Only maintainers changing the artwork need `gdk-pixbuf-thumbnailer` and the librsvg loader in WSL. To regenerate the resources from the fork root run

```bash
bash scripts/render-gear.sh
python3 scripts/compile-icon.py ytdlp-interface/brand/media-queue.svg ytdlp-interface/brand/media-queue.ico
```

The [Settings gear](../ytdlp-interface/brand/gear.svg) comes from EwP Transcripts. The renderer uses the transparent silhouette for Settings and generates a 72-frame sheet for the playlist loading animation. Retain the [credits](../ytdlp-interface/brand/CREDITS.txt) and [distribution terms](../ytdlp-interface/brand/LICENSE-ASSETS.txt) with the app. The dark download icon has a compact drawing for 16, 20 and 24 px and a larger drawing for the remaining seven sizes. Only the GUI embeds this icon. The desktop shortcut uses icon index 0 from that executable.

## Bundled typeface

The GUI embeds [Montserrat](../ytdlp-interface/fonts/Montserrat-Variable.ttf) from the EwP brand assets. The [SIL Open Font License](../ytdlp-interface/fonts/OFL.txt) ships in the ZIP under `licenses`. Windows loads the font privately for the GUI process. Segoe UI is the fallback.

## Dependencies

The bundled source archive includes a modified [Nana GUI library](https://github.com/cnjinhao/nana), [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo), libpng and [bit7z](https://github.com/rikyoz/bit7z). The application includes [JSON for Modern C++](https://github.com/nlohmann/json). The upstream Visual Studio projects remain in the tree. The WSL script is the tested build path for this fork.
