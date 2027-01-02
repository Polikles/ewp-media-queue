# Build and package the fork

## Windows x64 from WSL

Run the following from the repository root in x86-64 Ubuntu WSL with Python 3.12 or later, Git, Make, and `patch`:

```bash
python3 scripts/build-wsl.py
```

The build reads MSVC x64 headers and libraries, including ATL, and the Windows SDK from an existing Windows installation. The tested versions are MSVC 14.44 and SDK 10.0.26100.0. It uses Linux-native Clang, LLD, CMake, and 7-Zip, which it downloads from pinned, checksum-verified releases into the WSL cache on first use. Compilation and linking run inside WSL. The build patches a temporary Nana tree for compiler compatibility, fonts, menu layout, disabled labels, selectors, checkboxes and localized status rendering. It copies `control_marks.hpp`, `queue_font.hpp` and `ui_language.hpp` into that tree. Menu measurement and rendering share the same font. The original dependency archive stays intact.

The build produces `dist/01 - Start EwP Media Queue.exe` and `dist/ewp-fetch.exe` and copies the local media extension to `dist/queue-tools/`. To test on Windows, package the build below and follow the [first-run instructions](guide.md#start-and-upgrade) in a disposable folder. The finished GUI runs on Windows without WSL. Use `--output` to set the GUI path and `--jobs` to set the compilation concurrency. The CLI is written beside the GUI. `--cli-only` rebuilds just the console executable. Use the full build before packaging.

The script detects a recent Visual Studio installation and Windows SDK on the Windows system drive. Use WSL paths in `MSVC_ROOT` and `WINDOWS_SDK_ROOT` for other installations. Set `WINDOWS_SDK_VERSION` to select an installed SDK version explicitly.

## Local portable test archive

After compiling both executables, run these commands from the fork root in WSL.

```bash
python3 -B scripts/package-portable.py
python3 -B scripts/test-portable.py
```

The default and the explicit `--app-7zip` option produce the same package type. For [version 1.0.0](../ytdlp-interface/version.h) the published Windows asset is `dist/ewp-media-queue-1.0.0-win64-app-7zip.zip`. It includes the GUI, CLI, [media extension](../queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py), guides, example screenshots, `7z.dll`, notices, library source archives and integrity records. The test checks the exact file list. No media executables, Rust crate cache or FFmpeg build cache are required.

The first run obtains inputs from the [reviewed list](../packaging/inputs.json). The packager reads the DLL and license from the official installer without running it. It verifies staged members before replacing the output. File timestamps can change the archive digest. Record the SHA-256 of the actual ZIP and keep that copy for the [Windows checks](testing.md#companion-tools-and-public-artifacts). Test both a fresh setup and an [upgrade](guide.md#move-a-queue-between-versions) using that same archive. The internal `SHA256SUMS` describes files as packed.

For the published 1.0.0 archive, compare its SHA-256 with the [release report](reports/1.0.0.md). The build test compares packaged files with the checkout. Use the tagged sources for the original bundled guides. The guides on `main` now include the direct link and digest of the published ZIP.

The WSL cache lives under `$XDG_CACHE_HOME/ytdlp-interface-wsl` or `~/.cache/ytdlp-interface-wsl`. After populating the required caches, set `EWP_OFFLINE=1` to fail on missing inputs.

### Optional internal full portable build

Keep the following outputs separate from the 1.0.0 release. To evaluate bundling the four media executables later, first build the primary ZIP above, then run these additional commands in WSL.

```bash
python3 -B scripts/portable_crates.py --fetch
python3 -B scripts/package-portable.py --full
python3 -B scripts/package-portable.py --sources
python3 -B scripts/test-portable.py --full
```

The fetch step reads the pinned Deno Cargo.lock, obtains license inputs and verifies them without building Rust crates. Skip it on a prepared offline machine. The `-full-portable.zip` packager checks the locked runtime. An optional runtime directory after `--full` must contain all five matching files. The `-source-materials.zip` is a separate review artifact. See the [tool inventory](third-party.md) before considering distribution of this variant.

## Supplemental source review

This optional WSL step supports the internal full portable review. Use Python 3.12 with SQLite support and the verified release inputs. Obtain the [matching cache](reports/0.23-dependencies.md#ffmpeg-build-cache) separately. Keep it in a persistent directory outside Git. Set `cache` to that directory.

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
