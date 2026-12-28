# Windows checks for the fork

Use a disposable portable directory, a writable destination, three small videos with audio, one source with VTT captions, and a URL that returns an error. Keep source URLs and local state outside Git.

1. Check that the title, Settings, Windows file properties and ZIP filename agree with [version.h](../ytdlp-interface/version.h). Verify there is no GUI installer pointing at ErrorFlynn.
2. Stage three videos and the failing link. Verify inspection starts and media transfers wait. Select rows 1 and 3. Change the folder, set a 720p cap and choose WAV. Check that row 2 keeps its settings.
3. Set a low speed limit and start the selection. Stop the queue during the first transfer. Restart the GUI. Verify the stopped, queued and failed states persist. Check the output directory for unexpected new files.
4. Clear the speed limit and start only rows 1 and 3. Check both WAV files with FFprobe. Row 2 should remain queued. Change row 2 to MP3 and use **Start queue**. The failed URL should stay idle.
5. Inspect a captioned source. Save a single language as SRT using **Subtitles only**. Check the file contents and verify there is no media file for that job. Try original audio with a separate VTT file. Verify that a missing subtitle track leaves a subtitle-only job in error. Retry after choosing an available output.
6. Inspect a permitted unlisted source without signing in. Check that the format and subtitle menus show the discovered options. Compare known sizes plus unknown counts before and after restart. Record site rate limits separately from local conversion results.

## Language, menu and theme checks

For the seven-scale test matrix, the restore regression, package comparison and limits see [the 0.17 report](reports/0.17.0-dev.md). The tests cover seven DPI settings from 100% to 250%. Testing on different physical monitors or moving a window between them is outside the project scope.

Recorded results include [language selection and help in 0.15](reports/0.15.0-dev.md) and [menus, the upgrade and packaged guides in 0.16](reports/0.16.0-dev.md).

1. Start a disposable portable copy without a saved preference. Expect English and dark. Prepare a mixed queue without starting it. In **Settings → Preferences... → Interface**, select **Polski** and reopen the app. Check the same titles, formats, job order, destinations and statuses. Switch back to English using **Ustawienia → Preferencje... → Interfejs**.
2. Repeat in light and dark at 100%, 150% and 200% when available. Check the contrast slider at both ends. Test a saved custom palette separately. Look for clipped captions, low contrast, accidental italics and text running under controls.
3. Open **View**, **Settings**, **Queue actions**, the row context menu, **Parallel** and a nested column menu. Use arrows, Enter and Escape. Check for aligned labels, trailing checks, disabled actions and the longest Polish label. Dismiss the format dialog several times and verify the main window stays responsive. Fold and expand a group with an unknown subtotal. Check the compact and detailed tables.
4. Open format help and compare the pictured controls to the current settings. Check the aria2 indicator and SponsorBlock descriptions. Check both `pl,en` and `pl, en` in the subtitle filter.
5. Extract each portable archive separately. Inspect the English and Polish guides offline. All example pictures must resolve inside the extracted folder. Check for private titles, source links, account names, tokens and machine-specific paths.

Run `tests/ui_language.cpp` in WSL using the same flags as the subtitle test. See [ADR 0007](adr/0007-interface-language.md) for what should remain untranslated.

## Interface icon checks

After a full GUI build run `python3 -B scripts/test-ui-icons.py` in the same WSL environment. It renders a fresh set of frames in a temporary directory and checks for the resource names and PNG bytes in the GUI. A different rasterizer version can change the bytes. Check the [Windows artwork instructions](build.md#windows-artwork) before accepting changes.

1. In the detailed queue, toggle **Website column** between link only, text only and both. Confirm that the link stays centered and the source text has room.
2. Check argument label and clear controls with a saved set and after removing it. Check the clear buttons for subtitle defaults and the color editor.
3. View metadata with a string, number, Boolean, null, array and object. Show nulls, expand a nonempty container and verify empty containers retain their type. A scalar must never repeat as a child of itself.
4. Check information, confirmation, warning and error dialogs. Verify that changing the theme preserves the intended symbol. Repeat dark → light → dark at 100%, 125%, 150%, 175%, 200%, 225%, 250%, 275% and 300%. Record whether each test used physical or simulated DPI.

## Queue and format checks

1. Delay one extractor response by two seconds. Paste three URLs in Add links. Confirm the table immediately shows three inspecting rows with unknown sizes. Wait for the titles and ready count. Toggle **Extra columns → Format**, open a multi-selection and restart. Confirm the column persists and no media starts.
2. Offer two combined H.264/AAC streams, 360p and 1080p. Set a 2160p maximum. Open and dismiss **Advanced streams...**. Verify the 1080p stream with FFprobe. Check **Best available** independently of a lower saved preference.
3. Save MP4 with original audio, MKV with WAV and MP4 with Medium MP3 in different rows. Restart before starting. Check each output pair, the server request count and the two paths in a removal preview. Cancel without deleting files. Repeat with an existing companion filename and verify the old file remains unchanged.
4. Use authored German and French tracks, English audio with an original automatic track, and four other languages. In **Settings → Filter subtitle list...** enter `pl, es`. Expect three priority tracks and two other languages. Clear the filter. Select tracks in both sections, save and reopen the picker.

Run the portable subtitle grouping test in WSL.

```bash
g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/subtitle_list.cpp -o /tmp/ewp-subtitle-list
/tmp/ewp-subtitle-list
```

## Portable launcher and shortcut

Run `python3 scripts/build-shortcut-test.py` in WSL after the regular GUI build. On Windows run the following from the fork root. Use a fresh directory name. The program leaves a test link there for inspection. The test binary is excluded from the ZIP.

```powershell
$sample = Join-Path ([IO.Path]::GetTempPath()) ("Queue próba " + [guid]::NewGuid())
& .\dist\shortcut-test.exe $sample '.\dist\01 - Start EwP Media Queue.exe'
```

The check reads the saved Shell link back through COM. It validates the GUI path, working directory, icon and empty arguments, rejects missing targets and tries to redirect an existing link to a different executable. It never uses the real desktop. Check **Settings → Add desktop shortcut** on a test account separately, including any redirected Desktop known folder.

Inspect the blank queue, **Add links**, **Settings → Preferences...** and **Settings → Updates...**. Look for uniform button typography, a single muted label on each disabled action and the EwP gear. Enable an action and disable it again. Verify tab order, focus, contrast and long labels at several display scales.

## Browser drops and playlist loading

The WSL command above also builds `dist/drop-test.exe`. Use a visible disposable copy of the GUI on an interactive Windows desktop. Close other copies. The helper moves the pointer over the app and restores it without sending clicks. Keep the queue unobstructed. In PowerShell, run one probe at a time.

```powershell
$app = Get-Process -Name '01 - Start EwP Media Queue'
& .\dist\drop-test.exe $app.MainWindowHandle.ToInt64() $app.Id url
# Check the dialog, cancel it and run the second probe.
& .\dist\drop-test.exe $app.MainWindowHandle.ToInt64() $app.Id text
```

The test process calls Windows OLE with a synthetic URL and expects copy completion in under two seconds and an unchanged clipboard sequence. Check that the helper exits while **Add links** stays open with the query and fragment intact. If a probe blocks, cancel the dialog and record the failure. Repeat from Firefox and Chrome with a permitted URL, interact with each browser while the dialog is open, then cancel. No media download is required.

Use the playlist fixture below. Check **Please wait** on `PLQueueTestSlow`, then use Back while the gear turns. Repeat and wait for four available entries. Check `PLQueueTestError` removes the overlay and displays an actionable result. With Windows animations off, expect a static gear and the same controls.

## Queue layout

In WSL, build and run the projection and partial-edit regression test.

```bash
g++ -std=c++20 -Wall -Wextra -pedantic tests/queue_view.cpp -o /tmp/ewp-queue-view
/tmp/ewp-queue-view
```

On Windows use a disposable portable folder, at least two destinations and a mix of audio and video.

1. Click Output and Destination separately. Check that a folder-only edit preserves exact stream choices. Open the context menu and check the file commands.
2. Select rows 1 and 3. Check that the editor opens, a mode change previews their new estimate, and the total stays unchanged until Apply. Check Cancel and an attempted start with a pending edit. Apply a folder-only edit, then an output-only edit. Row 2 should keep its settings.
3. Enable **View → Group by folder**. Check a folder selection and a folded group. Restart. Compare the stored job order and selected formats with a TXT export. Check scrolling and unknown subtotals.
4. Switch to **Show advanced settings** and **Detailed columns and reordering**. Verify that controls remain reachable and the main window stays within the screen. Return to the regular table. Verify Settings offers Updates and no install starts from opening the menu.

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

## Explorer and removal on Windows

Use only disposable media and an isolated copy of the package. Prepare the [playlist fixture](#playlist-intake-on-windows) and its loopback server. Place `pl.vtt` next to the three MP4s on the server with this content.

```text
WEBVTT

00:00:00.000 --> 00:00:00.800
Sample
```

1. Turn off automatic removal of completed entries. Queue lessons 1 through 5 separately using test IDs `Qlesson0001` through `Qlesson0005`. Use a unique local destination, a filename template that includes the lesson title and an unrelated text file in the same folder.
2. Set **Save subtitle files** on lesson 1 only. Download lessons 1 through 4. Right-click lesson 1 and use **Show in File Explorer**. Confirm that Windows selects both the media and the VTT. Move both files away and repeat to check the warning, then restore the originals.
3. Ctrl-select lessons 1 and 3. Press Delete, check the paths, check **Delete files from disk** and cancel. Reopen the dialog. The box must be clear. Opt in and confirm. Check the original folder and the Windows Recycle Bin for both videos and the VTT. The other files must stay in place.
4. Remove lesson 4 without checking the box. Confirm the file stays in place. Lock lesson 2 without delete sharing. Choose **Remove completed items** with recycling. The dialog should identify the locked file. Restart and confirm lesson 2 is still done and lesson 5 is queued. Release the lock. Replace the file at the same path and verify the replacement survives another removal attempt. Put the original back and retry.
5. Set a 1 KB/s rate limit and start lesson 5. Cancel **Clear queue** once. Confirm it during transfer and check that yt-dlp stops, the queue empties and any partial file remains. Reopen and verify nothing restarts.
6. For a shared output, download two different rows sequentially using one constant output filename. Confirm they reference the same unchanged file. Attempt recycling one row. Both rows and the file should remain. Recycle both together and verify only one copy enters the bin.

## Destination space on Windows

Run the media and volume calculations in WSL.

```bash
g++ -std=c++20 -Wall -Wextra -pedantic tests/disk_space.cpp -o /tmp/ytdlp-space-test
/tmp/ytdlp-space-test
```

Use a disposable portable profile with three small, locally served MP4 files. For simulated sizes, close the GUI first and edit only the disposable records under `unfinished_qitems`. Keep the original URLs and local files. Restore the unmodified records before real transfers.

1. Give one video two `data.vidinfo.requested_formats` entries of 300 and 20 MiB using `filesize` in bytes. Use another folder on that volume for an MP3 job with an 18 MiB audio source. With early slot release enabled, expect 320 MiB of known output, 338 MiB of temporary files and a partial total of 658 MiB. Check the full destination path for both rows.
2. Assign a second volume to a WAV job. Use 120 seconds of 48 kHz stereo and a 12 MiB source. Expect about 21.97 MiB output and 33.97 MiB needed on that volume. Compare each free value with Windows. Use only disposable writable folders for transfers.
3. Set one destination to a missing test folder. Request a start. Create the folder, refresh the warning and check the new volume grouping. Refresh should wait for another click before starting.
4. To simulate a shortage without allocating space, give a merge two source sizes totaling 60% of the volume's free bytes. The output alone fits, but the merge needs about 120%. Test **Start queue**, single selection and retry of a failed transfer. Cancel each warning and check the destination for unexpected files.
5. Start only the smaller local jobs. The oversized unselected job should remain idle. Confirm that completed and skipped rows are excluded. Verify that changing a destination or output mode and reopening the report updates the affected volumes.

## Brief Windows file locks

In an isolated profile, hold a read handle without delete sharing on `ewp-media-queue.json` while adding three links. Release it 50 ms after `ewp-media-queue.json.tmp` appears. Confirm the settings file contains all three links and survives a restart. Repeat with a lock longer than the retry window and check that a persistent failure still triggers the queue recovery warning. Release the handle before closing the GUI.

## Queue export and engine updates

Run both suites in WSL from the repository root.

```bash
g++ -std=c++20 -Wall -Wextra -pedantic tests/queue_export.cpp -o /tmp/ytdlp-export-test
/tmp/ytdlp-export-test
g++ -std=c++20 -Wall -Wextra -pedantic tests/engine_update.cpp -o /tmp/ytdlp-update-test
/tmp/ytdlp-update-test
```

On Windows use an isolated portable installation with the playlist fixture above. Verify the absolute target with **Copy path** before testing an update. Use a disposable copy of the official Windows executable, never an engine in use by another application.

1. Prepare five rows in a known order. Complete the first, mark the second **Do not download** and select the second and fourth. Export all three scopes through **Export links to TXT**. Expect positions 3, 4 and 5 for unfinished, 2 and 4 for selected and all five for the entire queue. Check UTF-8 without a BOM and CRLF line endings. Cancel one Save As dialog and check the queue stays unchanged.
2. Run `.\yt-dlp.exe --ignore-config --simulate --print id --batch-file .\queue.txt` for each saved list. Confirm the same IDs in the same order. Keep the fixture installed for these checks.
3. Record the engine version and `Get-FileHash .\yt-dlp.exe`. Turn off **Check yt-dlp at startup**, restart and check for **Not checked**. Click **Check yt-dlp** or choose a channel offering a newer tag. Compare both versions. Verify the hash stays unchanged until installation. Repeat with startup checks enabled and follow the notice to **Updater**.
4. During a slow inspection and then a rate-limited transfer, verify the install button is disabled. Stop the transfer. With all jobs idle, cancel an update during download and check the original file and temporary directory cleanup.
5. In PowerShell, hold the test file open with `$lock = [IO.File]::Open((Resolve-Path .\yt-dlp.exe).Path, 'Open', 'Read', 'Read')`. Attempt the update. Expect an error and an unchanged executable. Release the handle with `$lock.Dispose()` before retrying.
6. On success, compare the installed SHA-256 with the official release asset digest. Check that selecting a channel with an older release cannot downgrade the engine. Close the GUI and verify `.\yt-dlp.exe --ignore-config --no-plugin-dirs --version` and the exported batches again. Run the offline suite below on the updated copy.

## Portable upgrade, annotated lists and the CLI

1. Close the GUI. In a disposable writable installation place an earlier `ytdlp-interface.json` with a known destination beside the executables. Remove any new settings from this test copy first. Check that the first launch creates `ewp-media-queue.json`, preserves the old file byte for byte and selects the intended destination.
2. Use **Import TXT...** for UTF-8 with a BOM, three valid local URLs, blank lines, an indented comment and a line beginning with `#` followed by a comma and an additional valid link. Verify exactly three ready and zero skipped. Stage, inspect and restart. Check the three rows remain idle.
3. Run the following in PowerShell from the repository root. The test uses a loopback server and disposable folders.

```powershell
python -B scripts/test-cli.py C:\path\to\extracted-package
```

Check offline planning, invalid inputs, an empty list, non-ASCII paths, same-name sources, all four modes, failure followed by success and a second run with no requests for completed items. Use FFprobe to verify output codecs. Keep external pipeline and transcription software out of this test.

## CLI help, network activity and failure categories

In WSL run the classification checks from the repository root.

```bash
g++ -std=c++20 -Wall -Wextra -pedantic tests/diagnostics.cpp -o /tmp/ewp-diagnostics-test
/tmp/ewp-diagnostics-test
```

On Windows use a clean test profile with no roaming EwP settings, ambient yt-dlp configuration or extra plugins. Close other test instances. The network test opens disposable GUI windows and makes one normal startup release check. Other fixtures use the loopback interface. Run both scripts from the repository root.

```powershell
python -B scripts/test-cli.py C:\path\to\extracted-package
python -B scripts/test-privacy.py C:\path\to\extracted-package
```

1. Check `--help` and `-h` in isolation from the engine. Require identical nonempty stdout, no stderr, version, all options, example usage, exit codes, no created files and exit 0. Check invalid invocations return 2 without result rows.
2. Compare HTTP 401, 403, 404, 410 and 429 from the local source with CLI `error_kind`, the original engine diagnostics and saved GUI titles. A bad item must leave later work eligible. Check the failed state after restart.
3. Compare a default startup with one after disabling engine checks. Verify a synthetic legacy token is absent from the new settings and the old file stays intact. A restored queue with completed inspections should generate no local requests.
4. Use `--observe` with a disposable older build for comparison. Sampling can miss transient connections. Check the server log for each media and icon request. Review [the verification report](reports/0.8.0-dev.md) before interpreting the results.

## Offline media tests

From the repository root, point the test runner at the extracted portable directory on Windows.

```powershell
python -B scripts/test-media.py C:\path\to\extracted-package
```

The runner uses Python for testing only. It generates short samples in a temporary directory and serves them on loopback. It checks AAC and Opus packet hashes, unsupported audio, a deliberately failed copy, the number of source requests, movie and companion file receipts for original audio, fallback MP3, WAV and explicit MP3, mixed playlist languages, manual overrides, translations, missing metadata, subtitle-only receipts and recorded final media with one or more subtitle files. Repeat after changing the engine or the media extension.

When documenting a new GUI, use approved screens with synthetic names and local media. Exclude real URLs, user paths, logs and account details.

## Queue backup and concurrent downloads

In WSL run the backup schema test alongside the existing disk and view tests.

```bash
g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/queue_backup.cpp -o /tmp/ewp-queue-backup
/tmp/ewp-queue-backup
```

1. In a disposable portable copy stage 77 synthetic rows across three folders. Keep four ready, including a video with MP3, and hold the others. Make at least one size unknown. Turn off early slot release and select **Parallel: 3**. Start the queue against a throttled loopback server. Compare active transfers at the server with the header. Check the current number, short title and percentage. Verify the fourth transfer waits for a slot.
2. Compare each completed **Size** with the sum of its actual files. Check that the **Remaining** total excludes completed and skipped rows. Drag the thumb to the last row, page back, use the wheel and verify the Format header and values are centered.
3. Export the entire queue to a private `.ewpq` file. Reimport it into the same queue and expect only the duplicate notice. Import into a new disposable profile and verify the order, three paths, custom filename, output modes, height, subtitle choices and status of every row. Confirm no download starts. A completed row must still say **done** after restart even without a media cache. It cannot authorize deletion.
4. Append a backup with a stopped row and a queued row. Confirm both stay idle after inspection and restart, custom arguments remain disabled and invalid files cannot add rows. Upgrade a copy of an earlier portable profile with App + 7-Zip. Verify the four installed media tool hashes remain the same.

## Completed jobs and stream stages

Run the new regression programs in WSL alongside the existing storage and view tests.

```bash
for name in queue_history transfer_progress disk_space queue_view; do
  g++ -std=c++20 -Wall -Wextra -Werror -pedantic "tests/$name.cpp" -o "/tmp/ewp-$name" || exit 1
  "/tmp/ewp-$name" || exit 1
done
```

1. In a disposable portable folder, turn off startup checks and automatic removal. Serve a synthetic split video and audio pair on loopback with Content-Length and throttling. Use a test-only extractor with two formats, video-only ID 137 with an inflated filesize_approx and audio-only ID 140. Keep the fixture outside release packages.
2. Stage two URLs and apply Automatic to both. Check **Auto**. With **Parallel** set to 1, start the queue. Open **Select formats** on the waiting item. Check the message, then stop only that item and verify the editor opens. Confirm the first continues.
3. Observe **1/2** then **2/2** in the header and row. Compare the estimate before transfer, during transfer and after merge. Restart. Check that the finished item retains the recorded files and the other stays idle. Repeat with five simultaneous transfers. Compare sampled TCP connections from the application tree against the fixture port and check again while idle.
4. With a fresh test profile, enable automatic removal and download a direct MP4. Expect no artificial stream counter. Confirm the item disappears and its file remains. Check the result after restart.

## Companion tools and public artifacts

1. Use a disposable folder and a known-good copy of each tool. Record file digests and versions. Close independent CLI tasks. Check that opening Updates leaves every executable unchanged.
2. Use test metadata for the matching repository, asset name, file length and SHA-256. Withhold a digest, then test a mismatch. Neither case should replace installed files. Test cancellation before extraction. Verify unrelated files and other installations remain unchanged.
3. Repeat with matching test archives containing Deno at the root and FFmpeg and FFprobe under the release bin directory. Confirm the selected names, byte contents, file identities and staging cleanup. Check ffplay separately when enabled. Hold only the second tool open without delete sharing. Verify the error, compare **both** hashes with the original pair and confirm staging cleanup.
4. Build the Windows fixtures in WSL using `python3 -B scripts/build-shortcut-test.py`. Run `dist\replacement-test.exe` on Windows. The synthetic cases cover cancellation, a lock, a later move failure with rollback and a successful replacement. The failure must remove a newly installed optional member and restore the old first member.
5. In a separate disposable copy, start with an older official engine. Verify the Stable and Nightly offers, cancellation of a companion download, the FFprobe lock, success after releasing it, and refusal to downgrade the engine. Compare installed files with separate official downloads. Compare the rolling FFmpeg tools with a dated build when available. Do not copy test settings into a release.
6. Build and [check App + 7-Zip](build.md#local-portable-test-archive). Record the ZIP hash and verify the included manifest, library sources, guides and DLL version. Run the [local website build](pages.md) separately.
7. Extract the ZIP to an empty writable folder in a disposable Windows profile. Confirm the only runtime file is `7z.dll`. Before installing tools, check CLI help, version and planning. Open **Settings → Updates...** and confirm that viewing versions writes no tool files. Install yt-dlp, Deno and FFmpeg separately. Check for FFprobe and run the CLI loopback suite.
8. Close an earlier installation with synthetic settings, queued work and a failed item. Back it up and extract the same ZIP over a copy. Compare settings, queue files and the four media executable hashes before starting the new GUI. Verify the preferences and both rows survived. Watch the test server for unexpected retries.

See [the 0.18 results](reports/0.18.0-dev.md) and [distribution checks](third-party.md#what-remains-before-public-distribution).
