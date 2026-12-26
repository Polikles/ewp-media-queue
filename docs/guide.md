# EwP Media Queue · Windows user guide

[Polska instrukcja](pl/guide.md) · [CLI reference](cli.md)

## Start and upgrade

Extract the complete Windows x64 ZIP to a writable folder. Keep the two EwP executables, yt-dlp, FFmpeg, FFprobe, Deno, 7z.dll and `queue-tools` together. Double-click `01 - Start EwP Media Queue.exe`. The app runs without WSL, Python or an account. Some sources require sign-in. Use media you have permission to download.

To add a shortcut, place the portable folder where you intend to keep it. Choose **Settings → Add desktop shortcut**. If the folder moves, rename or remove the old shortcut and create a new one. The app preserves any existing shortcut of the same name.

To upgrade, close the old app and back up the entire folder first. Extract the new ZIP separately. Copy your settings file and the `unfinished_qitems` folder together. Keep the same relative layout for destinations. On first launch the app copies a local `ytdlp-interface.json` to `ewp-media-queue.json` if the new file is absent. It leaves the old file in place. Check the engine path, output folders and pending jobs before starting. Avoid running two versions against the same queue.

## Prepare a queue

1. Open **Add links**, press Ctrl+V or drag a link from a browser onto the queue. You can continue using the browser during the review. Paste one or more HTTP(S) links or use **Import TXT...** to append a UTF-8 file. Review any invalid or duplicate entries before adding. The example uses placeholder URLs.
2. Select **Output** and a folder. **Browse...** changes the last location. **Default** selects your Windows Downloads folder. Select **Add to queue**.
3. For YouTube lists, select **Review playlists...**. The list shows **Please wait** while yt-dlp reads the playlist. **Back** cancels the review. Choose **This video only** for a linked video, **Entire playlist** for the available entries or check several rows and choose **Use selected**. Each video has its own queue entry.
4. Click a row's **Output** to choose audio, video, a resolution limit, subtitles or a separate audio file. Click **Destination** to change its folder. Check several rows or use Ctrl-click or Shift-click. In the side panel, change only the fields you want and choose **Apply changes**. A height limit alone affects only videos. **Cancel** clears the selection. Keep **Each queue item has its own download options** enabled in Preferences.
5. Check **Remaining** and **Disk space...**. Unknown estimates are marked separately. Merging and conversion may need additional temporary space.

**View → Group by folder** groups jobs without changing the order used for downloads and TXT exports. Click a folder header to collapse it or its checkbox to select the group. **View → Show advanced settings** reveals more options below the queue. Use **View → Detailed columns and reordering** for the technical table and drag-and-drop. Open **Settings → Preferences...** for the application settings. An asterisk on Settings signals an available yt-dlp update.

```text
# Module 1
https://example.org/lesson-1.mp4

  # This whole line is ignored, https://example.org/disabled.mp4
https://example.org/lesson-2.mp4#chapter
```

Blank and comment lines are ignored. A comma followed by a space separates links on one line. A bare comma or a fragment within a URL stays intact. For portable lists use one URL per line. **Queue actions → Export links to TXT** writes unfinished jobs excluding skipped rows, the current selection or the entire queue. Exported URLs retain order. Subsets selected from playlists stay individual links. Format choices and folders stay in the app.

## Move a queue between versions

For an existing portable installation, close the app, copy the **whole folder** and extract the matching `-app-only.zip` over the copy. Start the launcher in the copy. Your runtime tools, settings and unfinished jobs stay together. The smaller archive needs the installed runtime. Leave the old folder untouched until you have checked the new copy. Stop both apps before switching versions.

For a separate queue backup, wait for inspection to finish and stop downloads. Choose **Queue actions → Export queue backup...**. The private `.ewpq` file contains JSON with up to 1,000 current rows (32 MiB maximum), in queue order. It includes links, titles, output choices, destination paths, custom filenames, stream selections, subtitles and sections. If prompted, omit custom arguments unless you need them and can protect the file. They may contain credentials. Store the file privately.

In the other installation choose **Queue actions → Import queue backup...**. Open a file you trust and confirm the item count. Existing rows win when links match. The app appends new rows and checks unfinished sources again. Expect network requests for inspection. No media downloads start. Failed items wait for a retry. Completed rows are history only and cannot authorize deletion. Review imported paths and any disabled custom arguments before starting. Global preferences, cookies, tools, media and partial downloads are separate from the backup.

## Download and manage files

- **Parallel** sets the same limit as **Preferences → Queuing**. Start with two or three transfers for a large batch. The default is one. Lowering the limit lets current transfers finish. Post-processing may overlap with new transfers if enabled. A single selected job still starts just one download.
- **In progress** counts processed jobs in this run and shows how many are active. The second line shows the selected active row or the first active row and its current transfer stage or percentage. Individual streams can report separate percentages. Check each row for errors.
- **Size** prefixes estimates with `~`. When bytes are missing, the app can use duration and bitrate. A verified download replaces the estimate with the total of recorded files including separate audio and captions. **Remaining** excludes completed and skipped rows.

- After **Add to queue**, the queue shows **Inspecting** until source details arrive. Right-click a row and enable **Extra columns → Format** to see the file format in the compact view.
- **Select formats** offers MP4, MKV and Automatic. **Max height → Preferences** uses your current settings. In **Settings → Preferences... → yt-dlp → Preferred resolution**, choose **Best available** to prioritize resolution without a fixed target or **none** for the usual yt-dlp ranking. **Best available** removes the height preference. A 2160p limit selects up to 2160p, so a source that tops out at 1080p stays at 1080p. Use **Advanced streams...** to choose individual streams where available. Custom format arguments can override the presets.
- **Video + original audio**, **Video + WAV** and **Video + MP3** save the movie with sound and extract a second file from its first audio track, for example `Lesson.audio.wav`. Both files go to the same folder. Original copies the encoded stream where possible and falls back to MP3. Choose High, Medium or Low for MP3 encoding. Check both files before requesting removal from disk.
- **Video** normally saves a movie with sound. **Audio (original first)** copies the audio stream where possible and falls back to MP3 if copying fails. Choose **Audio (WAV)** or **Audio (MP3)** for a specific format.
- Choose **Subtitles only** or enable **Save subtitle files** alongside media. The default follows the audio language and prefers authored tracks. Right-click and choose **Select subtitles** to override it. The first group includes authored tracks and matches for the audio language. To filter the second group, enter codes such as `pl, en` in **Settings → Subtitle languages...**. A blank field shows all languages. Already checked tracks remain visible. A missing track may require a different selection. Only existing source captions are available.
- Use **Start queue** or **Queue actions → Start selected**. **Stop queue** holds work. Unfinished jobs return idle after restart. Retry failed jobs explicitly. Use **Show output** for details.
- Right-click a finished row and choose **Show in File Explorer**. To remove rows use Delete, **Remove completed items** or **Clear queue**. Leave **Delete files from disk** unchecked to keep files. Opting in requests the Windows Recycle Bin for verified outputs on local fixed drives. Review any retained rows after an error.

### Keep completed jobs and choose a container

After a normal restart, verified downloads remain **done** with their last measured size. **Show in File Explorer** uses the saved local file records. Leave **Settings → Preferences... → Queuing → Automatically remove completed queue entries (always keep files)** off to keep these rows. Earlier versions could omit them on exit. Upgrading does not scan your disk for missing history. A separately imported queue backup contains history without permission to open or remove local files.

**Auto** means yt-dlp chooses the container. A video can end up as WebM even if inspection suggested MP4. To request MP4 for a batch, select the editable videos, choose **Video container → MP4** in the side panel and click **Apply changes**. Review any advanced stream selections or custom format arguments separately. To change a job already waiting for a slot or downloading, stop that item in its context menu, then open **Select formats** again.

### Read the percentage and size

For a two-stream download, **1/2 100%** finishes the first stream, typically video. **2/2 5%** means the second stream, typically audio, is 5% complete. Joining and processing can still take time. A single stream has no stage counter. Custom arguments, external downloaders and section downloads may only show ordinary progress.

A [manifest estimate](https://github.com/yt-dlp/yt-dlp#differences-in-default-behavior) can be far off for a recorded live event. A listed bitrate may be much higher than the average. Where available, the app prefers exact lengths for matching streams. For regular video downloads it revises **~** using stream lengths and fragment estimates reported by yt-dlp during transfer. Merging and extra files can still change the final size. No separate media probe is sent for this correction.

## Repeat a batch in PowerShell

Open PowerShell in the portable folder. Run `.\ewp-fetch.exe --help` or `.\ewp-fetch.exe -h` for options, examples and exit codes. Save a list as `queue.txt`. Preview it without network access, then run a WAV batch. Use the same command later to skip successful URLs.

```powershell
.\ewp-fetch.exe --batch-file .\queue.txt --plan
.\ewp-fetch.exe --batch-file .\queue.txt --mode wav --output-dir .\audio --completed-file .\wav-done.txt
.\ewp-fetch.exe "https://example.org/lesson-1.mp4" --mode original --output-dir .\audio
```

Each result line is JSON. Only pass a `completed` result with a valid `path` to another tool. Use one success list per mode and destination. The list records exact URLs even if a file is later moved. To fetch a missing file again, remove its line from the success list. See the [CLI reference](cli.md) for errors and scheduled use.

## Troubleshoot a failed item

**Sign-in required** means the source asks for authentication. **Access denied** can also mean missing permissions. **Unavailable** suggests checking the link. For **Rate limited**, wait before retrying. Use **Show output** for the original reason. In the CLI, look for `error_kind` on failed rows and read stderr separately.

## Why does a download send data?

A download needs outgoing traffic. The client requests metadata and [media fragments](https://github.com/yt-dlp/yt-dlp/blob/master/yt_dlp/downloader/fragment.py). TCP also sends acknowledgments. For example, receiving 20 MB/s with 1,460 payload bytes per segment and one 40-byte acknowledgment per two segments gives about 274 kB/s in acknowledgments alone. This is an illustration of [TCP behavior](https://www.rfc-editor.org/rfc/rfc5681.html#section-4.2). Actual counts depend on the protocol, packet sizes, aggregate speed, VPN and where you measure them. The adapter total also includes other processes.

To investigate, open Windows Resource Monitor (resmon.exe), choose **Network**, and compare the Send and Receive columns for yt-dlp.exe, the GUI and other processes. Compare an active batch with a quiet period after transfers, inspections and update checks finish. Process counters may omit protocol overhead seen by the adapter. Sustained high sending while idle or unexpected destinations warrant investigation. A rate alone cannot identify the contents or origin of the traffic. Do not share source URLs or unredacted logs.

## Updates and privacy

Open **Settings → Updates...** to check versions. The startup check is optional. **Update yt-dlp** installs a newer version after you click while jobs are idle. Close independent CLI jobs first. The CLI uses the adjacent `yt-dlp.exe`. Check the GUI points to the same file. Install EwP Media Queue updates manually.

Queue icons are local. Restoring inspected jobs does not fetch icons. An unfinished inspection may still need the source. Opening **Updater** can check FFmpeg and Deno on GitHub even with the yt-dlp startup check off. Leave the optional token blank for public checks. If entered, it applies only to FFmpeg and Deno for this session. Earlier settings and backups may contain an old token. The app ignores that field and leaves original migration files untouched.

Keep TXT lists, settings, job records, logs and JSON results private. Links can grant access to unlisted materials. A separate application handles transcription and further processing.
