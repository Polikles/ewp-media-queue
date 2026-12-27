# Architecture and scope

EwP Media Queue has two Windows entry points. Both can run on a standard Windows x64 installation using the portable tools. The GUI is a fork of ErrorFlynn's Nana application. The console entry point is implemented in this fork.

| Boundary | Code | Responsibility |
| --- | --- | --- |
| GUI | [main.cpp](../ytdlp-interface/main.cpp), [queue.cpp](../ytdlp-interface/queue.cpp) | Stage and inspect jobs, edit selected rows, control transfers, restore unfinished work and completed history, manage recorded outputs. |
| Queue view | [Projection](../ytdlp-interface/queue_view.hpp), [Windows UI](../ytdlp-interface/queue_view.cpp) | Present folder groups and apply changes by job key. See [ADR 0004](adr/0004-queue-display.md). |
| Interchange | [intake.hpp](../ytdlp-interface/intake.hpp), [queue_export.hpp](../ytdlp-interface/queue_export.hpp) | Validate links and preserve ordering. TXT carries URLs only. [Queue backups](adr/0006-queue-backup.md) add versioned GUI job options and status. |
| Playlists | [playlists.hpp](../ytdlp-interface/playlists.hpp) | Identify YouTube contexts, enumerate selectable entries and target the selected video IDs. |
| Console | [fetch.cpp](../ytdlp-interface/fetch.cpp) | Validate a batch, consult an optional success list, run adjacent yt-dlp and emit per-item outcomes. |
| Diagnostics | [diagnostics.hpp](../ytdlp-interface/diagnostics.hpp) | Interpret explicit yt-dlp error text for GUI hints and failed CLI rows. Preserve the underlying message. |
| Processing | [Media plugin](../queue-tools/media/yt_dlp_plugins/postprocessor/queue_media.py) | Extract original audio with MP3 fallback, save a [separate audio file](adr/0005-video-and-audio.md) alongside a movie and match source subtitles to the audio language. FFmpeg and FFprobe handle media. |
| Maintenance | [engine_update.cpp](../ytdlp-interface/engine_update.cpp) | Check public releases, verify staged files and replace the configured engine after a click. The [companion tool updater](adr/0008-portable-tools.md) stages verified archives for FFmpeg and Deno. |
| Storage | [queue_storage.hpp](../ytdlp-interface/queue_storage.hpp), [output_files.hpp](../ytdlp-interface/output_files.hpp) | Save queue state and identify recorded files before Explorer selection or recycling. |

## Language and appearance

The [interface catalog](../ytdlp-interface/ui_language.cpp) translates menus, settings, statuses and dialogs. The GUI reads the saved language before creating windows. English and the dark theme are the defaults. The selected language takes effect on restart. A theme change takes effect immediately. See [ADR 0007](adr/0007-interface-language.md) and [the Windows guide](guide.md).

## State and privacy

Portable settings live in `ewp-media-queue.json`. A read-only installation can use the Windows roaming application data folder. Both pending jobs and retained completed records use the `unfinished_qitems` directory and the order recorded in settings. Keep these files together. Inspecting a link can contact the source and retrieve metadata before a download starts. Release checks contact upstream services. The CLI plan only reads local input.

Queue icons are bundled resources. The format viewer can retrieve a thumbnail URL from metadata. Optional SponsorBlock settings and engine configuration can introduce other requests. The FFmpeg and Deno update token, when provided, lives in the GUI for one session. Legacy token fields are ignored. See [ADR 0003](adr/0003-network-and-diagnostics.md).

Treat settings, inspection data, logs, success lists, URLs and JSON Lines as private. They can identify people, folders or unlisted materials. Release packaging uses an explicit allowlist. No pipeline credentials belong in the repository or portable ZIP.

A separate caller owns the schedule, source authorization, downstream handoff and any speech-to-text processing. The downloader supports source captions. It does not generate transcripts or invoke EwP Transcripts.
