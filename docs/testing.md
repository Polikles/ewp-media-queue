# Windows checks for the fork

Use a disposable portable directory, a writable destination, three small videos with audio, one source with VTT captions, and a URL that returns an error. Keep source URLs and local state outside Git.

1. Check that the title, Settings, Windows file properties and ZIP filename agree with [version.h](../ytdlp-interface/version.h). Verify there is no GUI installer pointing at ErrorFlynn.
2. Stage three videos and the failing link. Verify inspection starts and media transfers wait. Select rows 1 and 3. Change the folder, set a 720p cap and choose WAV. Check that row 2 keeps its settings.
3. Set a low speed limit and start the selection. Stop the queue during the first transfer. Restart the GUI. Verify the stopped, queued and failed states persist. Check the output directory for unexpected new files.
4. Clear the speed limit and start only rows 1 and 3. Check both WAV files with FFprobe. Row 2 should remain queued. Change row 2 to MP3 and use **Start queue**. The failed URL should stay idle.
5. Inspect a captioned source. Save a single language as SRT using **Subtitles only**. Check the file contents and verify there is no media file for that job. Try original audio with a separate VTT file. Verify that a missing subtitle track leaves a subtitle-only job in error. Retry after choosing an available output.
6. Inspect a permitted unlisted source without signing in. Check that the format and subtitle menus show the discovered options. Compare known sizes plus unknown counts before and after restart. Record site rate limits separately from local conversion results.

## Batch intake

Run the parser checks in WSL using a C++20 compiler.

```bash
g++ -std=c++20 -Wall -Wextra -pedantic tests/intake.cpp -o /tmp/ytdlp-intake-test
/tmp/ytdlp-intake-test
g++ -std=c++20 -Wall -Wextra -pedantic tests/playlists.cpp -o /tmp/ytdlp-playlists-test
/tmp/ytdlp-playlists-test
```

On Windows, import a UTF-8 TXT file with a byte order mark, a pair of links separated by a comma and space, a query containing a bare comma, a duplicate, a malformed line and a final unique link. Expect three accepted links and two distinct diagnostics. Verify that Cancel leaves the queue untouched. Choose a destination and output mode, add the links and reopen the queue. Verify input order, destination, output and idle state. Repeat the import to check duplicate detection.

## Playlist intake on Windows

Use a fresh disposable copy of the portable package. Copy [playlist_fixture.py](../tests/playlist_fixture.py) into `yt-dlp-plugins/local/yt_dlp_plugins/extractor/` beside the executable. Keep this extractor out of normal installations and release packages. Run the following in that disposable folder to check discovery.

```powershell
.\yt-dlp.exe --ignore-config --flat-playlist -J 'https://www.youtube.com/watch?v=Qlesson0002&list=PLQueueTest' | ConvertFrom-Json | Select-Object extractor,title
```

Expect `QueueTest` and `Sample course`. For transfer tests, serve a directory containing three short MP4 videos with audio named `lesson-1.mp4`, `lesson-2.mp4` and `lesson-3.mp4` using `python -B -m http.server 8765 --bind 127.0.0.1`. The GUI tests use only the generated videos. Playlist and format inspection work without the server.

1. Paste the test link above. Verify six positions, the linked video at 2, a private video at 3 and a repeat at 5. Try checking position 3. Check 4 and 1, then choose **Use selected**. Expect two independent rows in order 1, 4.
2. Pass the same link to the executable and choose **This video only**. Expect just lesson 2. Try a new link with `Qlesson0012` and `PLQueueTestError`. The linked video remains available when listing fails.
3. Enter `https://www.youtube.com/playlist?list=PLQueueTest` and another link ending in `list=PLQueueTestTwo`. Choose **Entire playlist** and then **Back** on the second list. Verify no partial additions. Repeat and accept both lists. Expect lessons 5, 6, 7, 9 and 10. Previously queued rows stay unchanged.
4. Set one inspection process in Settings. Close during inspection and restart. Verify initial output settings, job order, no transfer and at most one network inspection. Check that the job URLs contain only video IDs. Confirm the saved playlist positions in the local queue records.
5. Change the mode and folder of two non-adjacent rows together. Change the middle row separately. Restart and start only these three jobs. Verify the three destinations and file types with FFprobe.
6. In a clean installation without the fixture, repeat listing and subset inspection on a permitted public YouTube playlist. Verify real format lists and detection of already queued IDs when switching between long and short links.

## Offline media tests

From the repository root, point the test runner at the extracted portable directory on Windows.

```powershell
python -B scripts/test-media.py C:\path\to\extracted-package
```

The runner uses Python for testing only. It generates short samples in a temporary directory and serves them on loopback. It checks AAC and Opus packet hashes, unsupported audio, a deliberately failed copy, the number of source requests, mixed playlist languages, manual overrides, translations, missing metadata and subtitle receipts. Repeat after changing the engine or the media extension.

When documenting a new GUI, use approved screens with synthetic names and local media. Exclude real URLs, user paths, logs and account details.
