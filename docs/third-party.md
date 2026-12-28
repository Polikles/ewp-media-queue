# Tool sources and licenses

EwP Media Queue uses the official Windows releases below. The full portable ZIP contains the listed versions. With the smaller `-app-7zip.zip`, open **Settings → Updates...** to download the current media tools directly from their publishers. Downloading each tool requires a click.

| Component | Official release or source | Included in |
| --- | --- | --- |
| yt-dlp | [Windows 2026.12.12](https://github.com/yt-dlp/yt-dlp/releases/tag/2026.12.12) · [License information](https://github.com/yt-dlp/yt-dlp#licensing) | Full ZIP |
| FFmpeg and FFprobe | [yt-dlp FFmpeg Builds, Windows x64 GPL](https://github.com/yt-dlp/FFmpeg-Builds/releases/tag/autobuild-2026-12-26-18-48) · [Source](https://github.com/FFmpeg/FFmpeg/tree/d1fe9127943b4556c4b08a9da66933394a913e57) · [Build scripts](https://github.com/yt-dlp/FFmpeg-Builds/tree/d3f4736d0d6d4b6cb18681c5df810befa32b5aff) | Full ZIP |
| Deno | [Windows 2.9.10](https://github.com/denoland/deno/releases/tag/v2.9.10) | Full ZIP |
| 7z.dll | [7-Zip 26.06](https://github.com/ip7z/7zip/releases/tag/26.06) | Full ZIP and app-7zip |
| bit7z | [4.1.0 source](https://github.com/rikyoz/bit7z/tree/c81c6c1cbf44e148cd4b06f4bb69d7ea1e299742) | Built into the GUI |

Every application ZIP includes the matching bit7z and 7-Zip source archives in `licenses/sources/`. The `-app-only.zip` update keeps all installed tools. In each ZIP, `THIRD-PARTY.txt` lists the other libraries and credits. The `licenses/` folder holds the notices and the inventory of URLs and SHA-256 values for that package. Updates can change the files on disk.

The [application code](../LICENSE) retains the upstream MIT notice. The [EwP artwork terms](../ytdlp-interface/brand/LICENSE-ASSETS.txt) and [credits](../ytdlp-interface/brand/CREDITS.txt) apply separately. Third-party components retain their own licenses.

## What remains before public distribution

Check the files in the chosen ZIP. A small-package release can be checked independently of the media tools that users download later. For the full ZIP, confirm the applicable notices and provide access to the matching sources and build scripts next to the download. [GPLv3 §6(d)](https://spdx.org/licenses/GPL-3.0-or-later.html) allows equivalent access via a third party with clear directions. A source archive attached to the same GitHub release is another option.

See the [technical findings](reports/0.23-dependencies.md) and [packaging instructions](build.md#local-portable-test-archive).
