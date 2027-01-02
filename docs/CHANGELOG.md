# EwP Media Queue development changelog

Read from top to bottom. Each row describes a change since the preceding milestone. The first row compares the fork with the [ErrorFlynn baseline](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a4). Development builds were local previews. Package options from those builds are historical.

For current setup, see the [English guide](guide.md) or [Polish guide](pl/guide.md). The [detailed changelog](../CHANGELOG.md) lists individual changes in reverse order.

| Version | What changed | Verification |
| --- | --- | --- |
| 0.1.0-dev | Established a WSL build for Windows, independent versioning, editable queue selections and manual restart of pending work. | — |
| 0.1.1-dev | Added original audio extraction with MP3 fallback and matched captions to the audio language per item. | — |
| 0.2.0-dev | Added a review step for pasted links and TXT imports, including duplicates, output settings and destinations. | — |
| 0.3.0-dev | Added playlist selection. Each chosen video became a separate editable job. | — |
| 0.4.0-dev | Added per-drive estimates and space checks before starting or retrying transfers. | — |
| 0.5.0-dev | Added Show in File Explorer and optional disposal of verified output files through the Windows Recycle Bin. | — |
| 0.6.0-dev | Added TXT export and a click-to-install yt-dlp updater with size, digest and version checks. | — |
| 0.7.0-dev | Named the fork EwP Media Queue. Introduced `ewp-fetch` with offline planning, sequential batches and JSON Lines results. | [Report](reports/0.7.0-dev.md) |
| 0.8.0-dev | Expanded CLI help and diagnostics, removed remote site icons and limited optional update tokens to the current session. | [Report](reports/0.8.0-dev.md) |
| 0.9.0-dev | Redesigned the queue around inline edits, a multi-selection panel and optional folder grouping. | [Report](reports/0.9.0-dev.md) |
| 0.10.0-dev | Renamed the GUI launcher, added a desktop shortcut option and improved control typography. | [Report](reports/0.10.0-dev.md) |
| 0.11.0-dev | Added video plus separate audio, simplified format choices and prioritized authored and matching subtitles. | [Report](reports/0.11.0-dev.md) |
| 0.12.0-dev | Fixed browser drag and drop, showed playlist loading progress and added a global Best available setting. | [Report](reports/0.12.0-dev.md) |
| 0.13.0-dev | Added parallel transfer controls, live progress, measured output sizes and `.ewpq` queue backups. | [Report](reports/0.13.0-dev.md) |
| 0.14.0-dev | Retained completed jobs across restarts, distinguished transfer stages and refined size estimates. | [Report](reports/0.14.0-dev.md) |
| 0.15.0-dev | Added English and Polish interface selection, clarified subtitle filtering and refreshed in-app help. | [Report](reports/0.15.0-dev.md) |
| 0.16.0-dev | Aligned menus and controls across themes, revised the light palette and illustrated both guides. | [Report](reports/0.16.0-dev.md) |
| 0.17.0-dev | Corrected window scaling and stage reporting. Added archive checks and isolated extraction for Deno and FFmpeg updates. | [Report](reports/0.17.0-dev.md) |
| 0.18.0-dev | Pinned tool inputs, updated 7-Zip and bit7z and added recovery after failed multi-file updates. | [Report](reports/0.18.0-dev.md) |
| 0.19.0-dev | Kept channel jobs in their slots, recognized the YouTube Releases tab and added optional CLI duplicate skipping. | [Report](reports/0.19.0-dev.md) |
| 0.20.0-dev | Inventoried embedded Python and Deno dependencies and improved bilingual guide and website layout. | [Report](reports/0.20.0-dev.md) |
| 0.21.0-dev | Checked the FFmpeg source cache against the dated build and separated dependency evidence from application downloads. | [Report](reports/0.21.0-dev.md) |
| 0.22.0-dev | Replaced inherited interface icons with Kontur and Dwuton and corrected scalar values in the JSON viewer. | [Report](reports/0.22.0-dev.md) |
| 0.23.0-dev | Indexed Deno workspace licenses and extended the review of FFmpeg inputs and embedded Python modules. | [Report](reports/0.23.0-dev.md) |
| 0.24.0-dev | Tested online tool setup from a clean App + 7-Zip folder and included matching bit7z and 7-Zip sources. | [Report](reports/0.24.0-dev.md) |
| [1.0.0](https://github.com/Polikles/ewp-media-queue/releases/tag/ewp-v1.0.0) | Selected one App + 7-Zip archive for first use and upgrades. Aligned packaging, guides and the bilingual site. | [Report](reports/1.0.0.md) |
