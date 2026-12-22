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
```

On Windows, import a UTF-8 TXT file with a byte order mark, a pair of links separated by a comma and space, a query containing a bare comma, a duplicate, a malformed line and a final unique link. Expect three accepted links and two distinct diagnostics. Verify that Cancel leaves the queue untouched. Choose a destination and output mode, add the links and reopen the queue. Verify input order, destination, output and idle state. Repeat the import to check duplicate detection.

## Offline media tests

From the repository root, point the test runner at the extracted portable directory on Windows.

```powershell
python -B scripts/test-media.py C:\path\to\extracted-package
```

The runner uses Python for testing only. It generates short samples in a temporary directory and serves them on loopback. It checks AAC and Opus packet hashes, unsupported audio, a deliberately failed copy, the number of source requests, mixed playlist languages, manual overrides, translations, missing metadata and subtitle receipts. Repeat after changing the engine or the media extension.

When documenting a new GUI, use approved screens with synthetic names and local media. Exclude real URLs, user paths, logs and account details.
