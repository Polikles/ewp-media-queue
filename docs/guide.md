# EwP Media Queue for Windows

[Polska instrukcja](pl/guide.md) · [CLI reference](cli.md)

## Start and upgrade

1. [Download App + 7-Zip for Windows x64](https://github.com/Polikles/ewp-media-queue/releases/download/ewp-v1.0.0/ewp-media-queue-1.0.0-win64-app-7zip.zip) (`ewp-media-queue-1.0.0-win64-app-7zip.zip`). Use the same ZIP for [upgrades](#move-a-queue-between-versions).
2. For first use, extract the entire ZIP into an empty writable folder. Open **01 - Start EwP Media Queue.exe**. The GUI, CLI, media plugin and 7-Zip library are included. No installer, external 7-Zip, Python or WSL is required.
3. Connect to the internet. Go to **Settings → Updates...** and wait for version checks. Click **Update yt-dlp**, **Update Deno** and **Update FFmpeg**, one at a time. Wait for each to finish. FFprobe comes with FFmpeg. These buttons also install missing tools directly from their publishers.
4. Keep the default locations. Check that `yt-dlp.exe`, `deno.exe`, `ffmpeg.exe` and `ffprobe.exe` are beside `ewp-fetch.exe` before using the queue or running CLI downloads. Move the entire folder together.

[Release notes](https://github.com/Polikles/ewp-media-queue/releases/tag/ewp-v1.0.0) · ZIP SHA-256 `ca25b04a68468616573c996d0ebf5f9636459f466bc1d00f81f8653ceaa4c43d`

Only download material you have permission to access. This is especially important for unlisted recordings. Restricted material may require signing in (TBD).

- **Screenshots.** The examples use a development build with sample data. The version number may differ.
- **Language.** New profiles start in English with a dark theme. Open **Settings → Preferences... → Interface**. Select **Polski** under **Language** and reopen the app. To switch back, choose **Ustawienia → Preferencje... → Interfejs → Język aplikacji → English** and restart.
- **Appearance.** Try the dark or light theme on the **Interface** tab. Turn off your custom theme to see the built-in colors.
- **Desktop shortcut.** Move the folder to its permanent location, then select **Settings → Add desktop shortcut**. If the folder moves later, rename or remove the old shortcut before recreating it.

## Prepare a queue

1. Click **Add links**, paste with Ctrl+V or drop a link from your browser. In the dialog paste one HTTP(S) link per line, separate links with a comma and space, or choose **Import TXT...** and select a TXT file.
2. Choose **Output** and a destination. **Browse...** changes the folder. The app remembers your last choice. **Default** selects your Windows Downloads folder. These choices apply to the incoming batch.
3. For a YouTube playlist, choose **Review playlists...**. Long playlists can take longer to load. **Back** cancels review. Choose **This video only** for a linked video, **Entire playlist** for available entries, or check rows and choose **Use selected**. Each video gets its own row in the queue.
4. Choose **Add to queue**. Inspection contacts the source for metadata, formats and sizes. Wait for the titles and ready count. Downloads wait for a start command.

![Add links with two example URLs, a destination, a video preset and subtitle options](images/en-add.png)

### Use the same list in the GUI and CLI

```text
# Module 1
https://example.org/lesson-1.mp4

  # This line is ignored
https://example.org/lesson-2.mp4#chapter
```

Replace these example addresses with your links. Blank lines and lines starting with `#` after indentation are ignored. A comma inside a URL and a fragment such as `#chapter` stay intact.

## Edit one recording or several

Click **Output** in a row to change the preset, or **Destination** to send that item to a different folder. Right-click a row and choose **Select formats** for more control. If the item is waiting in an active queue or already downloading, stop that item before editing it.

For a batch, check at least two rows. Ctrl-click and Shift-click also work. In the side panel set only the fields you want to change, then click **Apply changes**. For example, change only the destination to keep each recording's format. **Cancel** clears the selection. If individual editing is unavailable, enable **Settings → Preferences... → Queuing → Each queue item has its own download options**.

![Two selected jobs with the batch editor, fields to change and estimated sizes](images/en-batch.png)

- **View → Group by folder** adds folder subtotals. Click a heading to collapse it or its checkbox to select all jobs in the group, including hidden rows. Grouping preserves download and export order.
- **View → Detailed columns and reordering** opens the technical table for drag-and-drop ordering. **Queue actions → Extra columns → Format** also works in the compact queue.
- **View → Show advanced settings** exposes extra controls. A check at the right of a menu label marks an active choice. A chevron opens a submenu.

## Choose the files to save

| Goal | Output | Files |
| --- | --- | --- |
| Watch the recording | **Video** | A movie with sound when available |
| Prepare audio for a local transcriber | **Audio (WAV)** | A WAV file, which can be large |
| Keep the source audio | **Audio (original first)** | A copy of the encoded audio when possible, with MP3 conversion on failure |
| Save compressed audio | **Audio (MP3)** | An MP3 at High, Medium or Low quality |
| Keep a movie and separate audio | **Video + original audio**, **Video + WAV** or **Video + MP3** | A movie with sound and a second file from its first audio track, for example `Lesson.audio.wav`, in the same folder |
| Get existing captions | **Subtitles only** | Selected caption files, if available |

**Video + original audio** uses the same MP3 fallback. For a fixed video container, choose **MP4** or **MKV**. **Automatic** can produce WebM even if inspection suggested MP4. To apply MP4 to several videos use **Video container → MP4** in the batch editor.

![Select formats with output, resolution limit, container and MP3 quality](images/en-format.png)

**Max height** caps resolution. A 2160p maximum can yield 1080p on a 1080p source. **Best available** prioritizes resolution without a fixed cap. **Preferences** uses **Settings → Preferences... → yt-dlp → Preferred resolution**, where **none** keeps yt-dlp's usual ranking. Click the information button for an explanation. Manual choices under **Advanced streams...** and custom format arguments can override the presets.

### Captions and language filters

Enable **Save subtitle files** to keep captions alongside media, or use **Subtitles only**. Right-click a job and choose **Select subtitles**. Without an explicit selection the app looks for the audio language and prefers authored captions. Clear a saved default selection if you want to return to automatic matching.

**Settings → Filter subtitle list...** limits the choices under **Other subtitles**. Both `pl,en` and `pl, en` show Polish and English where available. Leave the field blank for every language. Author tracks, matches for the audio language and checked tracks remain visible. Filtering the list does not select tracks or translate the recording. If a track is unavailable, choose another or save the audio for a separate transcription tool.

## Start, pause and verify

- **Parallel** sets the limit from 1 to 10, initially 1. Try two or three transfers for a larger batch. Lowering the limit keeps active downloads running. To overlap downloads with processing, enable **Start next item during processing** on the **Queuing** tab. The inspection limit is separate.
- Check **Remaining** and **Disk space...** before starting. The total excludes completed and skipped rows. The app also shows the number of files with unknown sizes. Merging and conversion may require extra space.
- Use **Start queue** or **Queue actions → Start selected**. **In progress** counts processed jobs in this run and shows the active count. The second line follows the selected active row or the first active job.
- **Stop queue** holds work. Restored jobs wait after restart. Resume with **Start queue**. Keep partial files and the same output path for a possible resume. Failed jobs require an explicit retry. Use **View → Show output** to investigate.

### Read the percentage and size

For a two-stream download, **1/2 100%** finishes the first stream, typically video. **2/2 5%** means the second stream, typically audio, is 5% complete. Joining and processing can still take time. A single stream has no stage counter. Custom arguments, external downloaders and section downloads may only show ordinary progress.

An estimate starts with `~`. After a verified download the size includes all recorded files, including separate audio and captions.

A [manifest estimate](https://github.com/yt-dlp/yt-dlp#differences-in-default-behavior) can be far off for a recorded live event. A listed bitrate may be much higher than the average. Where available, the app prefers exact lengths for matching streams. For regular video downloads it revises **~** using stream lengths and fragment estimates reported by yt-dlp during transfer. Merging and extra files can still change the final size. No separate media probe is sent for this correction.

### Find or remove files

Right-click a finished row and choose **Show in File Explorer**. To remove rows use Delete, **Remove completed items** or **Clear queue**. Leave **Delete files from disk** unchecked to keep files. If you opt in, check every listed path, including companions and captions. The app requests the Windows Recycle Bin for verified outputs on local fixed drives. Review any retained rows after an error.

Verified downloads normally remain **done** after restart. To keep them, leave **Settings → Preferences... → Queuing → Automatically remove completed queue entries (always keep files)** off. Upgrading cannot recover history omitted by earlier versions. An imported history entry has no local file permissions.

## Move a queue between versions

| What you need | How to do it |
| --- | --- |
| A URL list for another tool | **Queue actions → Export links to TXT**. Choose unfinished jobs excluding skipped rows, the selection, or the whole queue. Each video keeps its place in queue order. TXT contains only URLs. |
| A list with job options | Export and import a private `.ewpq` backup as described below. |
| Upgrade the app and keep your tools and history | Finish transfers and close the GUI and CLI. Copy the **whole portable folder**. Extract the new App + 7-Zip ZIP over the copy and confirm replacement. Start the copy and check tool paths, folders and jobs. Keep the original until verified. |

To move just the queue to a separate installation, [set up the new folder](#start-and-upgrade) first. With both apps closed, copy `ewp-media-queue.json` and `unfinished_qitems` together. Preserve relative destinations and partial files. When the current settings file is missing the app can import a local `ytdlp-interface.json`, keeping the original. Avoid running two versions against the same queue.

### Back up individual choices

For a separate queue backup, wait for inspection to finish and stop downloads. Choose **Queue actions → Export queue backup...**. The private `.ewpq` file contains JSON with up to 1,000 current rows (32 MiB maximum), in queue order. It includes links, titles, output choices, destination paths, custom filenames, stream selections, subtitles and sections. If prompted, omit custom arguments unless you need them and can protect the file. They may contain credentials. Store the file privately.

In the other installation choose **Queue actions → Import queue backup...**. Open a file you trust and confirm the item count. Existing rows win when links match. The app appends new rows and checks unfinished sources again. Expect network requests for inspection. No media downloads start. Failed items wait for a retry. Completed rows are history only and cannot authorize deletion. Review imported paths and any disabled custom arguments before starting. Global preferences, cookies, tools, media and partial downloads are separate from the backup.

## Repeat a batch in PowerShell

Open PowerShell in the portable folder. Run `.\ewp-fetch.exe --help` or `.\ewp-fetch.exe -h` for options, examples and exit codes. Export individual video links to `queue.txt` in the same folder. Replace the sample address below before running the single-item example. Preview it without network access, then run a WAV batch. Use the same command later to skip successful URLs.

```powershell
.\ewp-fetch.exe --batch-file .\queue.txt --plan
.\ewp-fetch.exe --batch-file .\queue.txt --mode wav --output-dir .\audio --completed-file .\wav-done.txt
.\ewp-fetch.exe "https://example.org/lesson-1.mp4" --mode original --output-dir .\audio
```

Each result line is JSON. Only pass a `completed` result with a valid `path` to another tool. Use one success list per mode and destination. The list records exact URLs even if a file is later moved. To fetch a missing file again, remove its line from the success list. See the [CLI reference](cli.md) for errors and scheduled use.

## Troubleshoot a failed item

**Sign-in required** means the source asks for authentication. **Access denied** can also mean missing permissions. **Unavailable** suggests checking the link. For **Rate limited**, wait before retrying. Use **Show output** for the original reason. In the CLI, look for `error_kind` on failed rows and read stderr separately.

## Why does a download send data?

A download needs outgoing traffic. The client requests metadata and [media fragments](https://github.com/yt-dlp/yt-dlp/blob/master/yt_dlp/downloader/fragment.py). TCP also sends acknowledgments. For example, receiving 20 MB/s with 1,460 payload bytes per segment and one 40-byte acknowledgment per two segments gives about 274 kB/s in acknowledgments alone. During testing we observed outbound traffic of a few hundred kB/s. This is an illustration of [TCP behavior](https://www.rfc-editor.org/rfc/rfc5681.html#section-4.2). Actual counts depend on the protocol, packet sizes, aggregate speed, VPN and where you measure them. The adapter total also includes other processes.

To investigate, open Windows Resource Monitor (resmon.exe), choose **Network**, and compare the Send and Receive columns for yt-dlp.exe, the GUI and other processes. Compare an active batch with a quiet period after transfers, inspections and update checks finish. Process counters may omit protocol overhead seen by the adapter. Sustained high sending while idle or unexpected destinations warrant investigation. A rate alone cannot identify the contents or origin of the traffic. Do not share source URLs or unredacted logs.

## Updates and privacy

Open **Settings → Updates...** to check versions. The default **Check yt-dlp at startup** checks for releases. Turn it off to skip that request. An asterisk on Settings signals an available update. **Update yt-dlp** installs a newer version when you click it **only while no links are being inspected and no downloads are running**. Close independent CLI jobs first. The CLI uses the adjacent `yt-dlp.exe`. Check the GUI points to the same file. Install EwP Media Queue updates manually.

Use the same **App + 7-Zip** archive for every [application upgrade](#move-a-queue-between-versions). It replaces the GUI, CLI, plugin, documentation and `7z.dll`. Installed media tools keep their versions until you update them separately. See `THIRD-PARTY.txt` and `licenses/PROVENANCE-app-7zip.json` for the package contents.

FFmpeg and Deno updates are independent of yt-dlp and application updates. Use the buttons in Settings **only after inspections and transfers finish**. The app compares each archive’s size and SHA-256 digest with the values published on GitHub. If verification fails, keep your current copy and try again later. The updater checks for locked files first and attempts to restore the previous set on a later replacement error. If it reports a rollback failure, close the tools and check the previous files under `.ewp-update-*/previous` in the tool folder. Verify both FFmpeg and FFprobe before retrying.

The language setting leaves the CLI, raw engine logs and source metadata unchanged. An unfinished inspection may reconnect to the source. Opening **Updater** can check FFmpeg and Deno on GitHub even with the yt-dlp startup check off. Leave the optional token blank for public checks. If entered, it applies only to FFmpeg and Deno for this session. Earlier settings and backups may contain an old token. The app ignores that field and leaves original migration files untouched.

Keep TXT lists, settings, job records, logs and JSON results private. Links can grant access to unlisted recordings that you may not have permission to share.
