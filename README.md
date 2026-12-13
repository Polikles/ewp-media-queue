# ytdlp-interface
This is a Windows graphical interface for [yt-dlp](https://github.com/yt-dlp/yt-dlp), that is designed as a simple YouTube downloader. Since v1.2, the interface also accepts non-YouTube URLs, so theoretically it can be used to download from any site that `yt-dlp` supports (see [the list](https://github.com/yt-dlp/yt-dlp/blob/master/supportedsites.md)).

To use, unpack the archive in a new folder at a location of your choice, and run `ytdlp-interface.exe`.

## Editing queued downloads

Select one row to edit it or use Ctrl-click and Shift-click to select several rows. When **Each queue item has its own download options** is enabled in Settings, each edit in the **Download options** panel applies to the selected rows that are available to edit. Active and completed downloads are excluded. Other settings on those rows keep their values.

Use **Select formats** on a single row to pick exact streams discovered for that URL. For a selection of several rows, use **Custom arguments** to apply a portable selector or download mode. Examples include `-f "bv*[height<=720]+ba/b[height<=720]"` for video up to 720p, `-f ba -x --audio-format wav` for WAV audio, and `--skip-download --write-subs` for available subtitle files.

The **Queue size** footer adds the available media-size estimates and counts entries without an estimate. Use the **Filesize** queue column to check individual estimates. Completed and skipped rows are excluded from the total. Playlists can be split into individual rows to inspect their sizes. Custom arguments, audio conversion, and section downloads may produce unknown sizes. The estimate covers media and excludes space needed for sidecars and temporary processing files.

## Download links for the latest version

64 bit: https://github.com/ErrorFlynn/ytdlp-interface/releases/download/v2.20.0/ytdlp-interface.7z

32 bit: https://github.com/ErrorFlynn/ytdlp-interface/releases/download/v2.20.0/ytdlp-interface_x86.7z

Windows 7 64 bit: https://github.com/ErrorFlynn/ytdlp-interface/releases/download/v2.20.0/ytdlp-interface_win7.7z

Windows 7 32 bit: https://github.com/ErrorFlynn/ytdlp-interface/releases/download/v2.20.0/ytdlp-interface_x86_win7.7z


---

## Building the source

### Windows x64 from WSL

Run the following from the repository root in x86-64 Ubuntu WSL with Python 3.12 or later, Git, Make, and `patch`:

```bash
python3 scripts/build-wsl.py
```

The build reads MSVC x64 headers and libraries, including ATL, and the Windows SDK from an existing Windows installation. The tested versions are MSVC 14.44 and SDK 10.0.26100.0. It uses Linux-native Clang, LLD, CMake, and 7-Zip, which it downloads from pinned, checksum-verified releases into the WSL cache on first use. Compilation and linking run inside WSL. The build applies the Nana compatibility patch to an extracted copy of the bundled library.

The result is `dist/ytdlp-interface.exe`. To test it on Windows, put it in a test folder with the portable release's `yt-dlp.exe`, `ffmpeg.exe`, `ffprobe.exe`, `deno.exe`, and `7z.dll`. The finished GUI runs on Windows without WSL. Use `--output` to set the executable path and `--jobs` to set the compilation concurrency.

The script detects a recent Visual Studio installation and Windows SDK on the Windows system drive. Use WSL paths in `MSVC_ROOT` and `WINDOWS_SDK_ROOT` for other installations. Set `WINDOWS_SDK_VERSION` to select an installed SDK version explicitly.

### Visual Studio

The project depends on four static libraries: [Nana C++ GUI library](https://github.com/cnjinhao/nana) v1.8 or later (at the time I'm writing this v1.8 is in development, so you must build branch `develop-1.8`), [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo), libpng, and [bit7z](https://github.com/rikyoz/bit7z).

The project uses a modified version of the Nana library (included in `ytdlp-interface dependencies.7z`). You can still link against the original library, but the modified version has features and behaviors not present in the original (as of June 2024). Most importantly, the modified library ensures that all interface elements follow the chosen color scheme, and that most interface elements scale properly with the system scale factor.

The program also uses [JSON for modern C++](https://github.com/nlohmann/json) to get media info from `yt-dlp.exe` and to read/write the settings file, but that's just a header file that's included in the project (you can replace it with its latest version if you really want to).

The source is built using Visual Studio 2026 (if you don't have it already, you can get the Community Edition for free). First, unpack the archive `ytdlp-interface dependencies.7z` in the same directory where you put `ytdlp-interface`. As a result, you will have the following directories next to each other: `bit7z`, `libjpeg-turbo-3.1.2`, `libpng`, `nana`, `ytdlp-interface`.

Next, you will need to build the dependencies. All of them have a solution file (`.sln`), except for libjpeg-turbo which uses CMake. In Visual Studio's "Get started" window, select "Open a folder", then select the folder `libjpeg-turbo-3.1.2`. You can then press F7 to build. Initially there is only the `x64-Debug` configuration, but you can add the rest by selecting `Manage configurations...` from the dropdown menu.

Once you have built all the depencencies, you should be able to build ytdlp-interface (all the dependency paths are already configured in the project).

---

<img width="822" height="682" alt="settings" src="https://github.com/user-attachments/assets/2bf18ef3-e3d7-4e4c-9641-01419e21a6aa" />

---

<img width="1002" height="735" alt="queue" src="https://github.com/user-attachments/assets/215bb101-fa44-4817-8fcb-2fc0e32c883e" />

---

<img width="1002" height="735" alt="output" src="https://github.com/user-attachments/assets/95fd8a51-9c1f-47c1-89fb-b07d6d4dcb60" />
