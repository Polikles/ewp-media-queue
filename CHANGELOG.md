# Fork changelog

Entries describe changes since the [ErrorFlynn baseline](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a4). Fork version numbers are independent of upstream and yt-dlp versions.

See the [development timeline](docs/CHANGELOG.md) for a short comparison of successive builds. Earlier packaging options below describe local tests.

## [1.0.0](https://github.com/Polikles/ewp-media-queue/releases/tag/ewp-v1.0.0) · 2027-01-02

[Windows checks and ZIP digest](docs/reports/1.0.0.md)

- Use a single **App + 7-Zip** ZIP for new installations and upgrades. The GUI, CLI, media plugin, archive reader, guides, notices and matching archive library sources travel together.
- Install yt-dlp, Deno and FFmpeg with FFprobe through **Settings → Updates...** on first use. Upgrading a closed installation keeps these tools, settings and queue files.
- Align the [English](docs/guide.md) and [Polish](docs/pl/guide.md) guides, CLI reference and website. Check the exact ZIP contents and the links in local website previews.
- Point the About dialog, guides, README and site to [Polikles/ewp-media-queue](https://github.com/Polikles/ewp-media-queue).
- Retire the separate application-only update. Keep full portable packaging available for internal evaluation.

## 0.24.0-dev (unreleased)

- Document and test a fresh portable setup with app-7zip and the existing updater. Keep the full ZIP for offline setup with fixed tool versions.
- Include the matching bit7z and 7-Zip sources in all three application ZIPs. Add an independent check for the two small packages.
- Simplify the [official source list](docs/third-party.md) and retain the [technical findings](docs/reports/0.23-dependencies.md) separately. See the [Windows results and ZIP hashes](docs/reports/0.24.0-dev.md).

## 0.23.0-dev (unreleased)

- Include a Deno workspace license index and shared license text references in the portable distribution.
- Preserve the icon renderer in the source materials. Check additional FFmpeg inputs, candidate notices and nested Python modules in the separate local evidence bundle.
- Record [Windows results and remaining distribution checks](docs/reports/0.23.0-dev.md). The five runtime tools are unchanged.

## 0.22.0-dev (unreleased)

- Replace inherited interface artwork with Kontur for controls, links and JSON types and Dwuton for message dialogs. Render both themes and disabled controls at nine scales.
- Correct the JSON viewer's handling of scalar values and scale the tree chevron and icon spacing.

## 0.21.0-dev (unreleased)

- Verify the official FFmpeg source cache against the dated build recipe and both Windows executables.
- Add a separate source evidence archive for dependency review, including the Python build inputs, file comparisons and Deno attribution leads. Keep the application packages independent of this archive.

## 0.20.0-dev (unreleased)

- Inventory the embedded Windows Python runtime, include three matching source releases and collect Deno dependency notices. Track the FFmpeg source cache separately.
- Improve the EN/PL guide tables, link labels and paragraph layout across screen sizes.
- Clarify sign-in requirements and how to handle queue files. Link to the Polish Transcripts site from the Polish page.

## 0.19.0-dev (unreleased)

- Keep channel jobs in their download slot between recordings. Recognize the YouTube Releases tab.
- Add optional `--skip-duplicates` to the CLI. Keep strict validation by default and report skipped rows in input order.
- Align both guides, the local website and the approved creator credit in preparation for the first public version, 1.0.0.

## 0.18.0-dev (unreleased)

- Pin the full portable runtime to reviewed Windows assets. Include 7-Zip 26.06, yt-dlp Stable 2026.12.12, Deno 2.9.10 and the dated 26 December FFmpeg and FFprobe builds.
- Use bit7z 4.1.0 with matching 7-Zip headers in the WSL build. Exclude the earlier bit7z tree.
- Check every selected tool before replacing files. Restore earlier members after a failed move and keep recovery files if rollback fails.
- Offer an application and DLL upgrade that preserves the other four tools. Retain the application-only option.
- Supply file checksums, third-party notices and a separate source materials archive. Record [live Windows update results](docs/reports/0.18.0-dev.md) and [distribution limits](docs/third-party.md).

## 0.17.0-dev (unreleased)

- Correct restored window dimensions and placement when the display scale changes.
- Read transfer stage events from the yt-dlp output pipe. Remove the old status helper and startup cleanup of an adjacent DLL.
- Report incomplete settings before saving or migrating a profile.
- Check FFmpeg and Deno archive origins, lengths and SHA-256 digests before extraction. Stage files in a new directory and replace only the requested tools.
- Compress the full portable ZIP more tightly while retaining standard Deflate and all five runtime files. Check each packed file against its source.
- Show the approved dark and light interfaces in the fork overview.

## 0.16.0-dev (unreleased)

- Align labels in the toolbar, row, format and parallelism menus. Reuse the queue check mark and put it on the right, with a matching chevron for submenus.
- Give the built-in light theme warm grey controls, a dark header with a green rule and alternating queue rows. Keep dark as the initial theme and retain saved choices.
- Match list highlights, slider accents, folder arrows and secondary window typography. Measure folder totals and protect the output label when the selection panel is open.
- Ship revised [English](docs/guide.md) and [Polish](docs/pl/guide.md) guides with three dark-theme examples in each language.

## 0.15.0-dev (unreleased)

- Add English and Polish UI selection under Preferences → Interface. Apply the saved language on restart. Keep engine options, job keys and CLI results stable. See [ADR 0007](docs/adr/0007-interface-language.md).
- Explain the subtitle list filter. Accept comma-separated language codes with optional spaces. Preserve authored, matching and checked tracks.
- Replace legacy format help artwork with a native-scale view of the current controls. Refresh information icons, light-theme contrast, SponsorBlock descriptions and progress rendering for tool updates.

## 0.14.0-dev (unreleased)

- Retain verified downloads and their file records after restart by default. Honor the explicit automatic removal preference.
- Show a stop-first message for waiting and active jobs. Change the video container for a selection and distinguish Automatic from the final file extension.
- Identify stream stages in normal downloads. Prefer exact lengths over estimates and refine regular video sizes as streams arrive.
- Document expected outbound traffic and how to check it in both user guides.

## 0.13.0-dev (unreleased)

- Add **Parallel** to the queue footer and a live header with the processed count, active transfers and current row progress.
- Export and import versioned `.ewpq` queue backups. Restore editable per-item settings and absolute destinations, skip duplicate URLs and keep completed entries as history. Leave imported custom arguments off.
- Show actual recorded output sizes on completion, use bitrate estimates where possible and label the unfinished total **Remaining**.
- Center Format, replace the compact queue scrollbar, render the About title at native resolution and give the Updater heading more space.
- Build an optional app-only upgrade ZIP that keeps existing tools and queue files.

## 0.12.0-dev (unreleased)

- Finish the browser drop before opening **Add links**. Preserve the clipboard and support Unicode URLs.
- Show **Queue: 0** immediately and count staged jobs. Add a translucent **Please wait** view with a spinning gear while reading a playlist. Keep Back available and respect the Windows animation setting.
- Offer **Best available** in the global yt-dlp resolution preferences and preserve the indices of existing saved options.
- Improve list highlights, left padding, arrows, disabled labels, checkboxes and radio buttons. Remove the outer arcs from the launcher icon.
- Clarify the fork's KnowledgeDB workflow and the separate ownership of the EwP brand and graphics.

## 0.11.0-dev (unreleased)

- Show pending rows and an inspection count after adding links. Make **Extra columns → Format** work in the compact queue.
- Keep the movie with sound and optionally extract a second file locally. Choose original audio with MP3 fallback, WAV or MP3.
- Start with container, height and MP3 quality choices. Move exact source formats to **Advanced streams...**. Add **Best available** alongside saved preferences and resolution limits.
- List authored tracks and the audio language before other subtitles. Filter the second group by language in Settings.
- Combine the dark launcher and download motif, remove the Settings gear backdrop and improve button text, spacing and check marks.

## 0.10.0-dev (unreleased)

- Launch the portable GUI from `01 - Start EwP Media Queue.exe`. The CLI name stays `ewp-fetch.exe`. **Settings → Add desktop shortcut** creates a link for the current user without replacing an existing file.
- Use the queue button typeface throughout the GUI and draw inactive labels once in a muted color. Add spacing to the input form and highlight its action when links are ready.
- Use the gear from EwP Transcripts in Settings. Preview the Orbit launcher icon pending design review.

## 0.9.0-dev (unreleased)

- Edit output and destination in the queue. Stage changes for multiple selected rows in a side panel. Preserve fields left unchanged.
- Group rows by folder and display known subtotals and unknown sizes without reordering downloads or TXT exports.
- Move the updater into Settings and advanced controls into View. Keep the technical table available for reordering.
- Use a navy and green default theme and a process-private Montserrat font. Keep the existing application icon.

## 0.8.0-dev (unreleased)

- Expand `ewp-fetch --help` with every option, examples, results and exit codes. Support `-h`. Test help and version without the engine.
- Explain common yt-dlp failures in inspection rows, the playlist chooser and download output. Add `error_kind` to failed CLI results and keep the original diagnostics on stderr.
- Replace network requests for website icons with a bundled link icon. Test default and disabled startup checks, local inspections and cache restoration on Windows.
- Keep the optional FFmpeg and Deno GitHub token in memory for one session. Ignore stored tokens when loading settings. Import settings without moving the original or copying its token.

## 0.7.0-dev (unreleased)

- Name the fork EwP Media Queue and its GUI `ewp-media-queue.exe`. Copy earlier local portable settings on first use and preserve the original.
- Share UTF-8 intake between the GUI and CLI. Ignore blank and full comment lines, preserve URL fragments and handle comma-separated links in the same order.
- Add `ewp-fetch.exe` with offline planning, single or sequential downloads, four media modes, per-item JSON Lines results and an optional TXT list of completed URLs. Include a URL key in output names to distinguish identical source basenames.
- Ship English and Polish guides and a CLI reference. Record the architecture and Windows checks in the fork.

## 0.6.0-dev (unreleased)

- Export unfinished, selected or all queue URLs as UTF-8 text for yt-dlp batch input. Preserve the order and protect an existing list if writing fails.
- Show a non-blocking yt-dlp update notice and an optional startup check. Compare full Stable and Nightly tags and expose the absolute engine path for CLI use.
- Require an explicit click with the queue idle. Verify size, SHA-256 and executable version in a temporary directory beside the target before replacing the engine.
- Fix first-page selection in Settings and prevent **Do not download** from marking the wrong row. Limit the shutdown scan to yt-dlp processes started by the GUI.

## 0.5.0-dev (unreleased)

- Select the recorded media and separate subtitle files for a job with **Show in File Explorer**.
- Review affected entries and output paths before removing a selection, a playlist group, completed jobs or the whole queue. Stop targeted work before clearing its records.
- Offer an unchecked **Delete files from disk** option for the Windows Recycle Bin. Check file identity and protect outputs used by other rows. Preserve failed operations for follow-up after restart.
- Extend the local test fixture and media checks to include final paths for separate captions alongside audio and video.

## 0.4.0-dev (unreleased)

- Review media estimates, temporary files, available space and shortfalls per destination volume in **Disk space...**. Inspect the full path of a selected job.
- Check space before starting the queue, a selection or a retry. Allow cancellation, a fresh check or an explicit override when space is low or a destination cannot be checked.
- Include input sizes for audio conversion, merge inputs, output rewrites and overlapping jobs. Show partial estimates when sizes are missing.
- Retry atomic queue and settings replacement briefly when a Windows reader holds a temporary sharing lock.

## 0.3.0-dev (unreleased)

- Choose the linked video, checked entries or all available videos when adding YouTube playlists. Mark unavailable and repeated entries and keep mixed batches in order.
- Inspect and edit each chosen video separately. Retain the source link and position when known. Use stable video IDs after a restart.
- Save initial batch options before inspection and respect the configured inspection limit after an interrupted session.

## 0.2.0-dev (unreleased)

- Review pasted URLs and UTF-8 TXT files before adding them to the queue. Preserve query strings and report invalid or repeated entries by line and position.
- Choose the destination, output mode, video height and separate or embedded captions for new rows. Use **Default** to return to Downloads.
- Display the actual file extension after a single original-first audio job completes.

## 0.1.1-dev (unreleased)

- **Audio (original first)** preserves supported streams, with an MP3 fallback on the downloaded source if extraction cannot copy the audio.
- Match the selected audio language independently for each item when subtitles are requested. Manual track selections still take priority.
- Include the local yt-dlp extension in the portable folder and add [offline regression checks](docs/testing.md#offline-media-tests).

## 0.1.0-dev (unreleased)

- Build and package a portable Windows x64 test copy from WSL.
- Edit destinations and download options for a selected subset of staged jobs.
- Choose video height, original audio, WAV, MP3, or subtitles only. Keep source subtitles as separate files and choose available automatic tracks.
- Show a queue subtotal and call out unknown estimates. Estimate the final WAV size separately from compressed source audio.
- Start or stop the whole queue or a selection. Keep failed items for manual retry and restore pending work without starting transfers.
- Use the fork version in the title, settings and Windows executable properties. Install GUI builds manually. Tool updates remain separate.

### Upgrade notes

Use a fresh folder for tests. The fork reads the previous MP3 checkbox from saved jobs and settings. New saves use named output modes. Back up the entire old configuration before switching builds.
