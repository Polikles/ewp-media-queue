# EwP Media Queue · Windows user guide

[Polska instrukcja](pl/guide.md) · [CLI reference](cli.md)

## Start and upgrade

Extract the complete Windows x64 ZIP to a writable folder. Keep the two EwP executables, yt-dlp, FFmpeg, FFprobe, Deno, 7z.dll and `queue-tools` together. Double-click `ewp-media-queue.exe`. The app runs without WSL, Python or an account. Some sources require sign-in. Use media you have permission to download.

To upgrade, close the old app and back up the entire folder first. Extract the new ZIP separately. Copy your settings file and the `unfinished_qitems` folder together. Keep the same relative layout for destinations. On first launch the app copies a local `ytdlp-interface.json` to `ewp-media-queue.json` if the new file is absent. It leaves the old file in place. Check the engine path, output folders and pending jobs before starting. Avoid running two versions against the same queue.

## Prepare a queue

1. Open **Add links...** or press Ctrl+V. Paste one or more HTTP(S) links or use **Import TXT...** to append a UTF-8 file. Review any invalid or duplicate entries before adding. The example uses placeholder URLs.
2. Select **Output** and a folder. **Browse...** changes the last location. **Default** selects your Windows Downloads folder. Select **Add to queue**.
3. For YouTube lists, select **Review playlists...**. Choose **This video only** for a linked video, **Entire playlist** for the available entries or check several rows and choose **Use selected**. Each video has its own queue entry.
4. Let inspection finish. With **Each queue item has its own download options** enabled, Ctrl-click separate rows or Shift-click a range to change their folder, output or maximum height together. Use **Select formats** on a single row to pick exact streams.
5. Check **Queue size** and **Disk space...**. Unknown estimates are marked separately. Merging and conversion may need additional temporary space.

```text
# Module 1
https://example.org/lesson-1.mp4

  # This whole line is ignored, https://example.org/disabled.mp4
https://example.org/lesson-2.mp4#chapter
```

Blank and comment lines are ignored. A comma followed by a space separates links on one line. A bare comma or a fragment within a URL stays intact. For portable lists use one URL per line. **Queue actions → Export links to TXT** writes unfinished jobs excluding skipped rows, the current selection or the entire queue. Exported URLs retain order. Subsets selected from playlists stay individual links. Format choices and folders stay in the app.

## Download and manage files

- **Video** retains the picture. **Audio (original first)** copies the audio stream where possible and falls back to MP3 if copying fails. Choose **Audio (WAV)** or **Audio (MP3)** for a specific format.
- Choose **Subtitles only** or enable **Save subtitle files** alongside media. The default follows the audio language and prefers authored tracks. Use **Subtitle tracks** to override it. A missing track may require a different selection. Only existing source captions are available.
- Use **Start queue** or **Start selected**. **Stop queue** holds work. Unfinished jobs return idle after restart. Retry failed jobs explicitly. Use **Show output** for details.
- Right-click a finished row and choose **Show in File Explorer**. To remove rows use Delete, **Remove completed items** or **Clear queue**. Leave **Delete files from disk** unchecked to keep files. Opting in requests the Windows Recycle Bin for verified outputs on local fixed drives. Review any retained rows after an error.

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

## Updates and privacy

Open **Settings → Updater** to check versions. The startup check is optional. **Update yt-dlp** installs a newer version after you click while jobs are idle. Close independent CLI jobs first. The CLI uses the adjacent `yt-dlp.exe`. Check the GUI points to the same file. Install EwP Media Queue updates manually.

Queue icons are local. Restoring inspected jobs does not fetch icons. An unfinished inspection may still need the source. Opening **Updater** can check FFmpeg and Deno on GitHub even with the yt-dlp startup check off. Leave the optional token blank for public checks. If entered, it applies only to FFmpeg and Deno for this session. Earlier settings and backups may contain an old token. The app ignores that field and leaves original migration files untouched.

Keep TXT lists, settings, job records, logs and JSON results private. Links can grant access to unlisted materials. A separate application handles transcription and further processing.
