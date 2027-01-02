# EwP Media Queue

**EwP Media Queue** is a portable Windows app for downloading video, audio and subtitles from YouTube and other sites supported by yt-dlp. It helps you organize recordings from courses, playlists and other sources before you download them. You can edit several jobs together, group them by folder or run recurring batches from the command line with `ewp-fetch`.

[Website](https://polikles.github.io/ewp-media-queue/) · [Strona po polsku](https://polikles.github.io/ewp-media-queue/pl.html) · [English guide](docs/guide.md) · [Polska instrukcja](docs/pl/guide.md) · [CLI reference](docs/cli.md) · [Development history](docs/CHANGELOG.md) · [Changelog](CHANGELOG.md) · [Engineering notes](docs/README.md)

**Windows x64 · Portable · 1.0.0 · English and Polish**

## Get the app

**[Download EwP Media Queue 1.0.0 for Windows x64](https://github.com/Polikles/ewp-media-queue/releases/download/ewp-v1.0.0/ewp-media-queue-1.0.0-win64-app-7zip.zip)** · 6.08 MB · [Release notes](https://github.com/Polikles/ewp-media-queue/releases/tag/ewp-v1.0.0)

Use the **App + 7-Zip** archive (`ewp-media-queue-1.0.0-win64-app-7zip.zip`) for both first use and upgrades. GitHub’s source archives are for developers.

<details>
<summary>SHA-256 for the Windows ZIP</summary>

`ca25b04a68468616573c996d0ebf5f9636459f466bc1d00f81f8653ceaa4c43d`

</details>

**First use**

1. Extract the entire ZIP into an empty writable folder and run `01 - Start EwP Media Queue.exe`. The ZIP includes the GUI, CLI, media plugin and `7z.dll`. You do not need an installer, Python, WSL or a separate copy of 7-Zip.
2. Connect to the internet and open **Settings → Updates...**. Wait for the version checks. Click **Update yt-dlp**, then **Update Deno**, then **Update FFmpeg**. Wait for each to finish. FFprobe comes with FFmpeg.
3. Keep the default paths so both the GUI and CLI find the tools. You can now move the entire folder together. The [media tools](docs/third-party.md) come directly from their publishers and may change independently of the app.

**Upgrading an existing copy?** Finish active jobs, close the GUI and CLI, and copy the entire portable folder. Extract the new App + 7-Zip archive over that copy. It replaces the application and `7z.dll` while keeping the installed media tools, settings and queue. Check the copy before removing the original. See [Move a queue between versions](docs/guide.md#move-a-queue-between-versions).

## Two views of the same queue

The app starts in English with the dark theme. Open **Settings → Preferences... → Interface** to change the theme or language. The screenshots show a Polish sample queue from a development build. The version in the title bar differs from 1.0.0. Click either screenshot to enlarge it.

| Dark (default) | Light |
| --- | --- |
| [![Dark queue showing six training recordings and their destinations](docs/images/queue-dark.png)](docs/images/queue-dark.png) | [![Light queue with the same recordings, formats and size estimates](docs/images/queue-light.png)](docs/images/queue-light.png) |

Select several rows to change a folder or output without overwriting the remaining options. Use **View → Group by folder** to check where the files will land.

![English interface with the selection editor open](docs/images/en-batch.png)

## Why I made this fork

I tried a number of downloaders for training recordings, including unlisted videos shared with me by link. Each was missing something I needed. I wanted to change destinations after adding a batch, group jobs by folder and run repeatable downloads from scripts.

[ErrorFlynn/ytdlp-interface](https://github.com/ErrorFlynn/ytdlp-interface) already covered much of the work. Its MIT license let me fork it and build the missing parts. **EwP Media Queue is an independent fork** with its own releases and version numbers.

The thin CLI wrapper, `ewp-fetch.exe`, handles a single URL or a TXT batch and reports each result separately. I use this design for KnowledgeDB, a work in progress that brings together data from different sources and formats. Media Queue stops at downloading media and available subtitles. A separate part of the pipeline can pass the downloaded files to [EwP Transcripts](https://github.com/Polikles/ewp-transcripts) for speech recognition.

## What changed in this fork

| Workflow | Upstream baseline | This fork |
| --- | --- | --- |
| Add links | Paste a link or multiple lines | Review dropped links, pasted text or UTF-8 TXT files. See skipped entries and choose settings before inspection |
| Add a YouTube playlist | Add a group and split it from the queue menu | Review loading progress, then pick the linked video, all eligible entries or checked rows as independent jobs |
| Edit queued jobs | Edit one job or share settings across the queue | Change one option or folder on a selection, including non-adjacent rows |
| Choose outputs | Manual streams, an MP3 checkbox and custom arguments | Choose quality and container presets, best available resolution, original audio, WAV, MP3, paired movie and audio files, or subtitles only |
| Choose subtitle languages | Manual track selection | Prioritize authored and audio-language tracks. Filter other languages and preserve manual selections |
| Review storage | Individual file estimates | Totals by destination, actual sizes for recorded files, output estimates and a per-volume space check including temporary files |
| Run a batch | Optional automatic starts | Explicit start and stop for the queue or selection, manual retry after failures |
| Find and remove files | Open a single inferred output or folder and remove queue entries | Select recorded media and subtitles in Explorer, confirm queue changes and optionally move files to the Recycle Bin |
| Reuse the queue | GUI queue records | Import and export TXT lists or [back up the queue](docs/guide.md#move-a-queue-between-versions) with per-row choices and destinations |
| Automate downloads | Call yt-dlp directly | Standalone CLI with offline planning, single and batch runs, a TXT success list and JSON Lines results |
| Install updates | GUI releases from the original project | Manual GUI updates, an optional yt-dlp startup check and a verified installation after you click. Separate FFmpeg and Deno controls |
| Build | Visual Studio projects | A repeatable Windows x64 build and local packaging from WSL |

The comparison uses the [upstream revision this fork started from](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a45333207ea0590119546f74557a305f24c). See the [fork changelog](CHANGELOG.md) for release notes.

## Get started

1. [Set up the media tools](#get-the-app) before adding links. To create a shortcut after choosing a permanent folder, select **Settings → Add desktop shortcut**.
2. Choose **Add links** or press Ctrl+V in the main window. Type or paste HTTP(S) links on separate lines or separate them with a comma and space. **Import TXT...** appends a UTF-8 list to the editor. Blank lines and lines starting with `#` after optional spaces or tabs are ignored. Review duplicates and malformed entries, choose the output and folder, then select **Add to queue** or [**Review playlists...**](#youtube-playlists).
3. Select rows with Ctrl-click or Shift-click. Keep **Each queue item has its own download options** enabled for independent editing. Click **Output** or **Destination** in a row to edit it. For several items use the checkboxes, edit just the fields you need in the side panel and choose **Apply changes**.
4. Choose **Parallel** to set the number of simultaneous transfers (1–10). Use **Queue actions → Start selected** for a subset or **Start queue** for all ready items. Items added later wait for a new start request.
5. Use **Stop queue** to stop active transfers and hold the remaining jobs. Reopening the application restores unfinished jobs without starting them. Select failed jobs separately to retry. If inspection failed, retry inspects the link again before you start the download.

The add dialog starts with the last destination. **Default** selects your Windows Downloads folder. Cancel leaves the queue and folder unchanged. With per-item settings enabled, newly added rows start with custom arguments off. Existing rows keep their settings. If shared options are enabled and jobs already exist, new jobs inherit those options.

Use **View → Group by folder** to compare output totals by destination. The # numbers still show the order used to download and export. **View → Show advanced settings** exposes subtitles, custom arguments and rate limits. **View → Detailed columns and reordering** restores the technical table for drag-and-drop ordering. The table uses local text and icons, without fetching thumbnails.

## YouTube playlists

When a link includes a playlist, choose the output and destination in **Add links** and click **Review playlists...**. The app asks yt-dlp for a list of videos in the background.

- **This video only** adds the video named in the link. You can use it while the list loads or if the playlist is inaccessible. A playlist-only link has no such button.
- **Entire playlist** adds every available video once. The list identifies unavailable entries, duplicates and videos already added.
- **Use selected** adds the checked videos in playlist order. Click a row or its checkbox. You can select one video or several non-adjacent ones.

For a mixed batch, choose a scope for each playlist. **Skip link** leaves that playlist out. **Back** discards all the proposed selections and returns to the editor. The queue changes only after the last choice.

Each new row targets a video ID and goes through its own format inspection. Reordering the source playlist later does not change those targets. Rows use the chosen folder directly and wait for an explicit start. To adjust just a few rows, keep per-item options enabled and select them before changing the output or folder.

The chooser applies to YouTube playlist links, including links passed to the executable. Older grouped jobs and collections on other sites retain their existing controls.

## Choose a format

- **Video** normally includes sound. In **Select formats**, choose MP4 (the fresh default), MKV or Automatic. Automatic displays **Auto** until the download finishes and can result in WebM. To request MP4 for multiple editable videos, use **Video container** in the selection panel. Stop a running or waiting job before changing its format. Choose **Preferences**, **Best available** or a maximum height. A 2160p cap accepts a 1080p source without upscaling. **Advanced streams...** opens exact source formats on supported entries. Changing the output mode or height clears manual stream selection.
- **Video + original audio**, **Video + WAV** and **Video + MP3** keep the movie and save a separate audio file from the same download in the GUI. Original tries to copy the first audio stream, with MP3 fallback. Use High, Medium or Low for MP3 encoding. Right-click a row and enable **Extra columns → Format** to see its output in the queue.
- `Audio (original first)` prefers an audio-only stream and can also extract audio from video. It keeps the encoded audio when possible. If the codec lacks an output mapping or the copy fails, it encodes MP3 from the same download. **Audio (WAV)** and **Audio (MP3)** use FFmpeg. Feed the resulting file to your downstream tools independently.
- **Subtitles only** downloads tracks supplied by the site. **Select subtitles** groups authored tracks and the audio language first. Limit other languages under **Settings → Filter subtitle list...** with codes such as `pl, en`. Clear the field to see all available tracks. Choose Auto, VTT or SRT. With no tracks checked, each item follows its audio language. Authored subtitles take priority over automatic captions. Select tracks explicitly to override that choice for all selected rows. Use **Save subtitle files** for separate files alongside media, or **Embed subtitles** for compatible video formats.

When the audio language is unknown or a matching track is missing, the media can still download. A subtitle-only job stays in the queue with an error so you can select a track manually. Look in **Show output** for the selected language or reason.

## Check disk space

**Size** shows a planning estimate prefixed by `~` until the job finishes. When byte counts are missing, the app can estimate from duration and stream rates. Standard downloads show stream stages such as **1/2** and **2/2** when yt-dlp selects separate tracks. Regular video estimates update as yt-dlp reports stream lengths. Completed jobs show the measured sum of their recorded files. **Remaining** shows the estimated media output for unfinished, unskipped rows. **Disk space...** groups those jobs by destination volume. Select a row to see its full folder path. Use **Refresh** to read current free space and recalculate after inspection or a drive change.

- **Output** estimates the files you keep. WAV uses duration, sample rate and channel count for 16-bit PCM, with a 48 kHz stereo fallback.
- **Temporary** allows for the source streams that may coexist with a merge or conversion. A direct download that only renames a partial file needs no extra copy. If post-processing can release a download slot early, the calculation allows all conversions to overlap. Otherwise it uses the largest temporary requirements up to the download limit.
- **Needed** adds output and temporary space. **Free** is the space Windows reports as available to your account. Folders sharing a volume draw on the same budget.
- **?** marks missing estimates. **Partial** means the known amounts fit, with some sizes still unknown. Examples include variable-rate MP3 output, subtitles, artwork, grouped playlists and custom arguments. A known input file still counts toward temporary space when its output size is unknown.

Starting or retrying downloads checks the requested jobs and includes active or waiting jobs on the same volumes. If the known amount exceeds free space or a destination is unavailable, choose **Cancel** to change the queue, **Refresh** to check again or **Start anyway** to proceed. Unknown sizes alone do not interrupt a start.

These are planning estimates. A check does not reserve space. Active and resumed jobs count at full size. The calculation assumes the GUI destination for media and work files. External yt-dlp settings or custom path overrides can send files elsewhere.

## Find and remove files

Right-click a job and choose **Show in File Explorer** to select its recorded media and separate subtitle files. The app opens each containing folder and selects the unchanged files there. **Open destination folder** opens the configured location even before downloading.

- Select one or more rows and press Delete or use the queue menu. **Remove completed items** targets successful jobs across the queue. **Clear queue** targets every job, including active jobs. Confirming stops the targeted transfers.
- Review the listed paths. **Delete files from disk** starts unchecked every time. **Remove** only removes entries. The optional automatic removal setting also keeps all files.
- To recycle the listed files, check the box and choose **Move to Recycle Bin**. This option is limited to verified files on local fixed drives. The app skips partial downloads, folders and files created after the preview. It never searches the folder for similar names.
- A locked, missing, changed or shared file can prevent recycling. Check the paths shown in the error report. Affected entries and their remaining outputs are retained across restart for manual follow-up. Files already moved are in the Windows Recycle Bin. To keep the remaining files, remove the entries with the box clear.

Verified downloads stay in the local queue across restarts with their last measured size and file records. Leave **Automatically remove completed queue entries (always keep files)** off under **Preferences → Queuing** to keep them. An upgrade cannot recreate rows discarded by older releases. A portable queue backup carries completed history without local file permissions.

## Process a recurring batch

Run `.\ewp-fetch.exe --help` or `.\ewp-fetch.exe -h` in PowerShell for all options and examples. Preview an exported list and run the eligible rows. Use a separate completed file for each output mode and folder.

```powershell
.\ewp-fetch.exe --batch-file .\queue.txt --plan --completed-file .\done-wav.txt
.\ewp-fetch.exe --batch-file .\queue.txt --mode wav --output-dir .\audio --completed-file .\done-wav.txt
```

Only `completed` results identify usable files. Failed rows include `error_kind` for triage. Capture stdout separately from diagnostics. See the [CLI contract](docs/cli.md) for a single URL, retry semantics and exit codes.

## Export links for the CLI

Choose **Queue actions → Export links to TXT** or right-click a queue row. **Unfinished (exclude skipped)** includes pending, active, stopped and failed jobs. **Selected** includes exactly the highlighted rows. **Entire queue** includes everything still on screen, even completed and skipped items. Exporting does not start, stop or edit jobs.

The UTF-8 file contains one URL per line in queue order. It does not carry format selections, folder overrides, cookies or GUI options. Treat the file as private. URLs can contain unlisted video IDs, access tokens or signed query strings. A legacy grouped playlist exports its source URL. Use separate video rows to retain a subset.

Open PowerShell in the portable folder to check the engine and preview a batch without downloading media.

```powershell
.\yt-dlp.exe --version
.\yt-dlp.exe --ignore-config --simulate --print title --batch-file .\queue.txt
```

For a WAV batch with the bundled FFmpeg, use the same executable without launching the GUI.

```powershell
.\yt-dlp.exe --ignore-config --ffmpeg-location . --extract-audio --audio-format wav --paths .\audio --batch-file .\queue.txt
```

## Manage yt-dlp

Choose **Settings → Updates...** to open the Updater page. An asterisk on Settings signals a new yt-dlp version. **Copy path** copies the absolute executable path for another tool or script. The GUI and your CLI can use that same Windows executable. Keep the installation folder stable if a pipeline relies on its path.

- **Check yt-dlp at startup** checks the chosen channel in the background. Turn it off to use **Check yt-dlp** on demand. New installations start on Stable. Existing settings keep their channel. Selecting a different channel checks its latest release.
- **yt-dlp update available** opens the version comparison. Click **Update yt-dlp** to install once inspections and transfers finish. Stop any independent CLI jobs using the executable first. An older release on another channel is never offered as an upgrade.
- The updater checks the exact Windows asset from the official [Stable](https://github.com/yt-dlp/yt-dlp/releases) or [Nightly](https://github.com/yt-dlp/yt-dlp-nightly-builds/releases) repository over HTTPS. It verifies the staged file against the size and SHA-256 digest in the [GitHub release metadata](https://docs.github.com/en/rest/releases/releases#get-the-latest-release), then checks its reported version before replacing the target in place. The hash and executable come from the same provider. There is no independent signature verification.
- If a check fails, the file is locked or the download is cancelled, review the status in **Updater** and retry when ready. Custom builds with other executable names require manual updates. The engine check needs no account or private repository token.

The FFmpeg and Deno controls use the same release metadata for size and SHA-256 checks on their respective ZIP files. The installer checks the whole selection before replacement. If a later move fails, it tries to restore the previous files. Keep a backup in case restoration fails or the process is interrupted.

## Maintenance and privacy

Install application updates manually. Close both programs and back up your settings and pending queue. Keep both executables and the matching `queue-tools` folder together. Follow the [migration guide](docs/guide.md#start-and-upgrade) to copy settings from the previous portable version. This fork does not install GUI releases from ErrorFlynn. The portable `yt-dlp.exe` also works from the command line.

The startup option controls the yt-dlp check only. Opening **Updater** can also query FFmpeg and Deno release information.

The website column uses a local icon. Restoring inspected jobs does not fetch remote icons. A pending inspection may still contact a source. The optional GitHub token for FFmpeg and Deno lasts for the current session only. Older settings and backups may contain an earlier token. See the [privacy review](docs/reports/privacy-0.17.md) for network triggers and sensitive local files.

See [outgoing traffic during downloads](docs/guide.md#why-does-a-download-send-data) for the role of requests, acknowledgments and adapter counters.

Treat settings, output logs and the `unfinished_qitems` folder as private. They can contain source URLs and inspection metadata. Keep them out of commits, test packages and screenshots.

See the [1.0.0 checks and ZIP digest](docs/reports/1.0.0.md), [build instructions](docs/build.md), [Windows checks](docs/testing.md), the [website build and publishing guide](docs/pages.md) and the [security review](docs/reports/security-0.17.md). See the [tool sources and licenses](docs/third-party.md) and the [live update results](docs/reports/0.18.0-dev.md).

## Code, artwork and brand

The software is available under the [MIT license](LICENSE). Preserve the upstream copyright and license notice.

**Damian Szczęch / Etyka w Pętli owns the EwP Media Queue name, EwP brand and the supplied EwP visual assets**, including the launcher icon, gear artwork and [Kontur and Dwuton interface icons](ytdlp-interface/brand/ui). The gear was created by Cyryl. See the [credits](ytdlp-interface/brand/CREDITS.txt) and [asset terms](ytdlp-interface/brand/LICENSE-ASSETS.txt).

Permission to modify the software does not grant permission to modify the EwP artwork or branding. Redistribute the supplied assets unchanged with the program and retain their credits, or replace them with your own name and artwork. Third-party components and fonts retain their own licenses.
