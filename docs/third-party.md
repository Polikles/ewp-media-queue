# Tool sources and licenses

The **App + 7-Zip** download includes [7-Zip 26.06](https://github.com/ip7z/7zip/releases/tag/26.06) (`7z.dll`) and uses [bit7z 4.1.0](https://github.com/rikyoz/bit7z/tree/c81c6c1cbf44e148cd4b06f4bb69d7ea1e299742) in the GUI. Matching source archives are in `licenses/sources/`. See [THIRD-PARTY.txt](../packaging/THIRD-PARTY.txt) for library credits and `licenses/` in the ZIP for terms, upstream URLs and SHA-256 values.

On first use, **Settings → Updates...** downloads the media tools separately after you click each update button. Installed versions can change independently of the app.

| Tool | Official Windows releases |
| --- | --- |
| yt-dlp | [yt-dlp](https://github.com/yt-dlp/yt-dlp/releases) · [License information](https://github.com/yt-dlp/yt-dlp#licensing) |
| Deno | [Deno](https://github.com/denoland/deno/releases) |
| FFmpeg and FFprobe | [yt-dlp FFmpeg Builds](https://github.com/yt-dlp/FFmpeg-Builds/releases) |

The [application code](../LICENSE) retains the upstream MIT notice. The [EwP artwork terms](../ytdlp-interface/brand/LICENSE-ASSETS.txt) and [credits](../ytdlp-interface/brand/CREDITS.txt) apply separately. Third-party components retain their own licenses.

<a id="what-remains-before-public-distribution"></a>

## Distribution checks

The [1.0.0 release verification](reports/1.0.0.md) covers the published App + 7-Zip archive. For future releases, verify the [archive contents](build.md#local-portable-test-archive), notices and digest against the selected file. Keep all notices and credits with the application.

A future full portable package would also distribute the four media executables. Revisit the [separate dependency review](reports/0.23-dependencies.md) for the exact builds before adding that variant to Releases.
