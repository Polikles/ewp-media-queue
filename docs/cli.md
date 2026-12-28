# ewp-fetch CLI contract

[English guide](guide.md) · [Polska instrukcja](pl/guide.md)

**First use.** Extract the **App + 7-Zip** ZIP for Windows x64. Open the GUI once and follow the [tool setup steps](guide.md#start-and-upgrade) or [instrukcja po polsku](pl/guide.md#uruchomienie-i-język). With the default locations, `yt-dlp.exe`, `deno.exe`, `ffmpeg.exe` and `ffprobe.exe` sit beside `ewp-fetch.exe`. Help, version and `--plan` work before setup. Downloads require the engine. Upgrading the application preserves the media tools.

Use the Windows console program beside the portable tools. It runs one yt-dlp process per eligible URL, in input order. The GUI can remain closed. No GUI settings, pending jobs or custom yt-dlp configuration files are read. Only original-first mode loads the packaged media plugin. If the GUI uses an external engine, this CLI still calls the adjacent `yt-dlp.exe`.

## Commands

Run `ewp-fetch.exe --help` or `ewp-fetch.exe -h` to list all options and examples. Both forms and `--version` work without yt-dlp. Use them on their own. They write to stdout and return 0. Unknown options, no arguments or mixing help with a download return 2 with diagnostics on stderr.

```powershell
.\ewp-fetch.exe --help
.\ewp-fetch.exe --version
.\ewp-fetch.exe "https://example.org/lesson.mp4" --mode video --output-dir .\video
.\ewp-fetch.exe --batch-file .\queue.txt --skip-duplicates --plan --completed-file .\wav-done.txt
.\ewp-fetch.exe --batch-file .\queue.txt --skip-duplicates --output-dir .\audio --mode wav --completed-file .\wav-done.txt
```

| Argument | Meaning |
| --- | --- |
| URL or `--batch-file FILE` | Choose exactly one. Use HTTP(S) links or UTF-8 text with optional BOM. Blank lines and lines beginning with `#` after spaces or tabs are ignored. Comma plus space or tab separates links. A fragment within a URL is preserved. |
| `--plan` | Validate input locally and print the ordered plan. No engine call, metadata lookup, folder creation or changes to the success list. Availability and formats are unknown until a download runs. |
| `--output-dir DIR` | Required for downloads. Missing directories are created. Paths are relative to the caller's working directory unless absolute. |
| `--mode MODE` | One of `video` (default), `wav`, `mp3` or `original` for stream copy with MP3 fallback. Use separate invocations for different output recipes. |
| `--skip-duplicates` | Keep the first occurrence of each exact input URL. Mark later rows as skipped, even when the first attempt failed. Without this option duplicates invalidate the batch. |
| `--completed-file FILE` | Optional UTF-8 TXT list of exact URLs already completed. Its parent directory must exist. Use a file distinct from the input. Omit for a one-off run. |

Use individual media links. Resolve playlist-only YouTube links in the GUI and export the selected videos. A watch link with playlist context targets the linked video. Collection expansion and source subtitle selection belong to the GUI or direct yt-dlp. Pass custom engine arguments directly to yt-dlp.

## Results for a caller

Read stdout as UTF-8 JSON Lines. Each row has a one-based `index`, the input `url`, the requested `mode` and a `status`. Read diagnostic text from stderr separately. Keep both private. Do not mix the two streams. A syntactically valid example record follows.

```json
{"index":1,"url":"https://example.org/lesson.mp4","mode":"wav","status":"completed","path":"C:\\Audio\\lesson.wav","engine_exit":0}
```

| Status | Action |
| --- | --- |
| `planned` | The URL is eligible in preview mode. |
| `skipped` | The URL was in the success list or was repeated with `--skip-duplicates`. Repeats include `"reason":"duplicate"`. No request was made for this row. |
| `completed` | yt-dlp reported a final file that exists. Use the returned absolute `path`. It can refer to an existing file. Never infer the extension from the mode. |
| `failed` | Inspect diagnostics and retry deliberately. The process continues after an individual engine failure. A file may already exist after a recording error. |

### Failure details

When `status` is `failed`, use `error_kind` for triage and keep stderr for the original diagnostic. These categories interpret the final English yt-dlp error. Different sites and engine releases may use different wording.

| `error_kind` | Evidence or action |
| --- | --- |
| `sign_in_required` | HTTP 401 or an explicit request to sign in. Review authorized access manually. |
| `access_denied` | HTTP 403 or restricted media. Login alone may be insufficient. |
| `unavailable` | HTTP 404, HTTP 410 or an explicit removal or unavailability message. Check the URL. |
| `rate_limited` | HTTP 429 or an equivalent response. Defer the job. |
| `unsupported_url` | The engine rejected the URL. Malformed input caught before launch instead returns 2 without a job record. |
| `engine_error` | Other engine failure. Inspect stderr before deciding whether to retry. |
| `local_error` | A local problem prevented launch, verification or recording. Check the executable, output and success list. |

The optional `engine_exit` is the yt-dlp process result. A zero value alone does not establish a valid handoff. Require `status == "completed"` and verify the path. Output names include the source ID, a stable URL key and the mode to distinguish different lessons with the same basename.

- Exit 0 means the invocation succeeded. Empty and comment-only batches return 0 without rows.
- Exit 1 means at least one item failed. Keep the successful records.
- Exit 2 means invalid input, setup failure or a reporting problem. Invalid UTF-8 and malformed links reject the entire batch before transfer. Duplicate input URLs also reject it unless you use `--skip-duplicates`. The success list always requires unique URLs. A later write failure can leave partial results.

## Repeated jobs

Keep one writer and a separate success list for each mode and destination. The CLI appends and flushes each successful URL. Failed downloads stay eligible. The list records downloads only. It does not check whether files still exist or whether another application processed them. A changed query string makes a new URL. Use a new list or remove a line deliberately to fetch an item again.

A scheduler such as a future KnowledgeDB wrapper supplies approved URLs, captures each result and manages its own downstream retry state. A crash between writing a file, recording success and delivering stdout may require reconciliation. Keep job results until downstream processing has acknowledged them. This program never runs transcription, schedules itself or updates dependencies during a batch.
