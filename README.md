# ytdlp-interface for Windows

This independent fork of [ErrorFlynn/ytdlp-interface](https://github.com/ErrorFlynn/ytdlp-interface) helps you prepare batches of training videos, audio files and source subtitles for local use. It runs on Windows x64. The current development version is **0.3.0-dev**.

## What changed in this fork

| Workflow | Upstream baseline | This fork |
| --- | --- | --- |
| Add links | Paste a link or multiple lines | Review pasted links or UTF-8 TXT files, see skipped entries, and set options before inspection |
| Add a YouTube playlist | Add a group and split it from the queue menu | Pick the linked video, all eligible entries or checked rows before creating individual jobs |
| Edit queued jobs | Edit one job or share settings across the queue | Change one option or folder on a selection, including non-adjacent rows |
| Choose outputs | Manual streams, an MP3 checkbox and custom arguments | Video with a height limit, original audio, WAV, MP3 and subtitles only |
| Review storage | Individual file estimates | Per-item estimates, a known subtotal and a count of unknown sizes |
| Run a batch | Optional automatic starts | Explicit start and stop for the queue or selection, manual retry after failures |
| Install updates | GUI releases from the original project | Independent versioning and manual GUI replacement. Separate controls for yt-dlp, FFmpeg and Deno |
| Build | Visual Studio projects | A repeatable Windows x64 build and local packaging from WSL |

The comparison uses the [upstream revision this fork started from](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a4). See the [fork changelog](CHANGELOG.md) for release notes.

## Get started

1. Extract the portable test ZIP to a new writable folder. Keep the executable, companion tools and `queue-tools` folder together. Launch `ytdlp-interface.exe` directly on Windows. WSL is only needed for [building and packaging](docs/build.md).
2. Choose **Add links...** or press Ctrl+V in the main window. Type or paste HTTP(S) links on separate lines or separate them with a comma and space. **Import TXT...** appends a UTF-8 list to the editor. Review duplicates and malformed entries, choose the output and folder, then select **Add to queue** or [**Review playlists...**](#youtube-playlists).
3. Select rows with Ctrl-click or Shift-click. Keep **Each queue item has its own download options** enabled for independent editing. Choose a destination and output mode below the queue.
4. Use **Start selected** for a subset or **Start queue** for all ready items. A single selection uses **Start download**. Items added later wait for a new start request.
5. Use **Stop queue** to stop active transfers and hold the remaining jobs. Reopening the application restores unfinished jobs without starting them. Select failed jobs separately to retry. If inspection failed, retry inspects the link again before you start the download.

The add dialog starts with the last destination. **Default** selects your Windows Downloads folder. Cancel leaves the queue and folder unchanged. With per-item settings enabled, newly added rows start with custom arguments off. Existing rows keep their settings. If shared options are enabled and jobs already exist, new jobs inherit those options.

## YouTube playlists

When a link includes a playlist, choose the output and destination in **Add links...** and click **Review playlists...**. The app asks yt-dlp for a list of videos in the background.

- **This video only** adds the video named in the link. You can use it while the list loads or if the playlist is inaccessible. A playlist-only link has no such button.
- **Entire playlist** adds every available video once. The list identifies unavailable entries, duplicates and videos already added.
- **Use selected** adds the checked videos in playlist order. Click a row or its checkbox. You can select one video or several non-adjacent ones.

For a mixed batch, choose a scope for each playlist. **Skip link** leaves that playlist out. **Back** discards all the proposed selections and returns to the editor. The queue changes only after the last choice.

Each new row targets a video ID and goes through its own format inspection. Reordering the source playlist later does not change those targets. Rows use the chosen folder directly and wait for an explicit start. To adjust just a few rows, keep per-item options enabled and select them before changing the output or folder.

The chooser applies to YouTube playlist links, including links passed to the executable. Older grouped jobs and collections on other sites retain their existing controls.

## Choose a format

- **Video** uses the configured preferences. Use **Max height** to cap the video resolution for a selection. Use **Select formats** on a single item for exact streams. Changing the output mode or height clears the manual stream selection.
- `Audio (original first)` prefers an audio-only stream and can also extract audio from video. It keeps the encoded audio when possible. If the codec lacks an output mapping or the copy fails, it encodes MP3 from the same download. **Audio (WAV)** and **Audio (MP3)** use FFmpeg. For local transcription, open the resulting audio or video in [EwP Transcripts](https://github.com/Polikles/ewp-transcripts).
- **Subtitles only** downloads tracks supplied by the site. **Subtitle tracks** lists languages from the current item and labels automatic tracks. Choose Auto, VTT or SRT. With no tracks checked, each item follows its audio language. Authored subtitles take priority over automatic captions. Select tracks explicitly to override that choice for all selected rows. Use **Save subtitle files** for separate files alongside media, or **Embed subtitles** for compatible video formats.

When the audio language is unknown or a matching track is missing, the media can still download. A subtitle-only job stays in the queue with an error so you can select a track manually. Look in **Show output** for the selected language or reason.

The **Queue size** footer excludes completed and skipped rows. WAV estimates use duration, sample rate and channel count for 16-bit PCM, with a 48 kHz stereo fallback. MP3, subtitle files, unsplit playlists, custom arguments and some sources have unknown sizes. The total excludes temporary processing space and separate captions.

## Maintenance and privacy

Install GUI updates manually. Close the app and back up your settings and pending queue before replacing the executable and its matching `queue-tools` folder. This fork does not install GUI releases from ErrorFlynn. The portable `yt-dlp.exe` also works from the command line.

Treat settings, output logs and the `unfinished_qitems` folder as private. They can contain source URLs and inspection metadata. Keep them out of commits, test packages and screenshots.

See [build instructions](docs/build.md), [Windows checks](docs/testing.md) and the [MIT license](LICENSE).
