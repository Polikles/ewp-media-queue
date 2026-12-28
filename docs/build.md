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

Run the full build first. From the repository root in WSL, create and check the following local artifacts.

```bash
python3 -B scripts/portable_crates.py --fetch
python3 -B scripts/package-portable.py
python3 -B scripts/package-portable.py --app-7zip
python3 -B scripts/package-portable.py --app-only
python3 -B scripts/package-portable.py --sources
python3 -B scripts/test-portable.py
```

All filenames start with `dist/ewp-media-queue-<version>-win64`. The version comes from [version.h](../ytdlp-interface/version.h).

| Suffix | Intended use | Runtime files included |
| --- | --- | --- |
| `.zip` | Fresh, self-contained Windows folder | yt-dlp, FFmpeg, FFprobe, Deno and 7z.dll |
| `-app-7zip.zip` | Start with online tool setup or upgrade the app and archive reader | 7z.dll |
| `-app-only.zip` | Upgrade a closed installation and preserve every installed tool | None |
| `-source-materials.zip` | Review upstream notices, sources, scripts, checksums and dependency references | No runnable application |

For the smaller packages alone, run the two commands with `--app-7zip` and `--app-only` after compilation, then `python3 -B scripts/test-portable.py --small`. They use the application library inputs and omit the external media tools. All application ZIPs include the verified bit7z and 7-Zip sources under `licenses/sources/`. The small-package test requires neither a prior full ZIP nor the Rust or FFmpeg cache.

To start with app-7zip, extract it to an empty writable folder and use the [first-run instructions](guide.md#start-and-upgrade). Keep the completed folder together. To reproduce the pinned media tools offline, use the full ZIP.

Use a copy of the previous portable installation for either small upgrade. Back up the entire folder and queue before overwriting files. The [guides](guide.md#move-a-queue-between-versions) cover migration. Keep the original ZIPs. Each archive's `SHA256SUMS` applies only to its own files at creation time.

The first run obtains public files from [the reviewed list](../packaging/inputs.json). The builder checks the inherited archive before using selected libraries, then obtains the selected bit7z and 7-Zip sources. The full packager verifies the published yt-dlp, FFmpeg and Deno checksum files and the extracted Windows files. It reads `7z.dll` and the original license from the official installer as archive members without executing it. An optional runtime directory argument to the full command must provide all five exact binaries. It cannot change the approved versions. Archive and license inputs are still required.

The first command populates and checks the Rust license cache for the full ZIP and source materials. It reads the pinned Deno Cargo.lock, downloads registry archives from static.crates.io and obtains additional pinned repository texts. It never builds these crates. The two overlays do not require Rust inputs. Omit the fetch step on a prepared offline machine.

The cache lives under `$XDG_CACHE_HOME/ytdlp-interface-wsl` or `~/.cache/ytdlp-interface-wsl`. After populating it, use `EWP_OFFLINE=1` for repeated packaging. This switch makes missing locked source inputs fail immediately. The separate compiler and Linux archiver bootstrap needs its own populated cache. Review a new upstream file before changing the lock. See the [inventory and outstanding checks](third-party.md).

All three application ZIPs carry the GUI, CLI, guides, example screenshots, [media extension](../queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py), application license, library notices, font and brand terms. Each includes its own runtime inventory. The full ZIP uses standard Deflate level 9 via Linux 7-Zip. The other archives use Python Deflate. Leave room for temporary staging. The packager reads back the member list and bytes before replacing the output. File timestamps can change the archive digest. Run the [Windows checks](testing.md#companion-tools-and-public-artifacts) against an isolated extraction. Public distribution is a separate decision.

## Supplemental source review

This optional WSL step works independently of the four standard artifacts. Use Python 3.12 with SQLite support and the verified release inputs. Obtain the [matching cache](reports/0.23-dependencies.md#ffmpeg-build-cache) separately. Keep it in a persistent directory outside Git. Set `cache` to that directory.

```bash
set -e
python3 -B scripts/test-ffmpeg-cache.py
python3 -B scripts/verify-ffmpeg-cache.py "$cache/download-cache.zip" > "$cache/review.tmp"
mv "$cache/review.tmp" "$cache/review.json"
python3 -B scripts/ffmpeg_secondary.py "$cache/download-cache.zip" "$cache/review.json"
python3 -B scripts/test-nested.py
python3 -B scripts/package-portable.py --evidence "$cache/review.json"
python3 -B scripts/test-evidence.py
```

The cache verifier reads the upstream archive as data, recreates download keys and checks the selected source revisions and binaries. The secondary pass keeps about 2.2 GiB of verified compressed sources under the WSL cache in `ytdlp-interface-wsl/ffmpeg-inputs/<cache-sha256>/`. Run with space for both the original download and this copy. A second run verifies and reuses the saved inputs. It does not execute build recipes. The evidence packager checks both generated files under `review/` against [the pinned digests](../packaging/ffmpeg-cache.json). Recheck the underlying inputs if they change. The first evidence build also downloads comparison inputs from [the review lock](../packaging/python-review.json). It requires the same Rust cache as the full ZIP. Set `EWP_OFFLINE=1` for subsequent builds. The separate `-source-evidence.zip` contains source archives, inventories and reports. Keep it local. It excludes the Actions cache, comparison executables, installers and wheels. It has no effect on application startup, updates or portable ZIP contents.

## Windows artwork

The WSL GUI build requires `gdk-pixbuf-thumbnailer` and the librsvg loader. On Ubuntu these are provided by `libgdk-pixbuf2.0-bin` and `librsvg2-common`. [The renderer](../scripts/ui_icons.py) reads [the 14 interface SVGs](../ytdlp-interface/brand/ui) in the temporary build tree. It renders PNGs for both palettes from 100% through 300% in 25-point steps, including muted label and clear buttons. The GUI embeds the frames as named Windows resources. Windows needs no separate SVG software or icon files. The CLI skips this step.

The regular build uses the committed launcher and gear resources. To regenerate these from the fork root run

```bash
bash scripts/render-gear.sh
python3 scripts/compile-icon.py ytdlp-interface/brand/media-queue.svg ytdlp-interface/brand/media-queue.ico
```

The [Settings gear](../ytdlp-interface/brand/gear.svg) comes from EwP Transcripts. The renderer uses the transparent silhouette for Settings and generates a 72-frame sheet for the playlist loading animation. Retain the [credits](../ytdlp-interface/brand/CREDITS.txt) and [distribution terms](../ytdlp-interface/brand/LICENSE-ASSETS.txt) with the app. The dark download icon has a compact drawing for 16, 20 and 24 px and a larger drawing for the remaining seven sizes. Only the GUI embeds this icon. The desktop shortcut uses icon index 0 from that executable.

## Bundled typeface

The GUI embeds [Montserrat](../ytdlp-interface/fonts/Montserrat-Variable.ttf) from the EwP brand assets. The [SIL Open Font License](../ytdlp-interface/fonts/OFL.txt) ships in the ZIP under `licenses`. Windows loads the font privately for the GUI process. Segoe UI is the fallback.

## Dependencies

The inherited archive supplies the modified [Nana GUI library](https://github.com/cnjinhao/nana), [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo), libpng and zlib. The project includes [JSON for Modern C++](https://github.com/nlohmann/json). The WSL builder excludes historical bit7z sources and builds bit7z 4.1.0 with 7-Zip 26.06 headers. Use a fresh WSL build for packaging. The inherited Visual Studio projects do not implement this dependency selection.
