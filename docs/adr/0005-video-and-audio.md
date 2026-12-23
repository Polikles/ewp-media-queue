# ADR 0005 · Derive a separate audio file from the saved video

Status: Accepted.

## Context

A training recording may need a playable movie and an independent file for speech recognition. Two queue entries for the same URL can select different soundtracks and duplicate transfers. Each movie still needs one editable job and one destination.

## Decision

Use a single GUI job. Let yt-dlp select and merge the source streams, including sound. Apply the requested video container by remuxing where possible. After the movie reaches its destination, the bundled postprocessor reads its first audio stream with FFmpeg. A source may require separate video and audio requests during the initial download. Creating the additional file requires no further media request.

Use the original encoding when requested and supported, falling back to MP3 on copy failure. WAV and MP3 are explicit alternatives. The MP3 presets map High, Medium and Low to VBR quality values 0, 4 and 7. A failed extraction leaves the movie on disk. Publish completed audio next to the movie with an `.audio` suffix and a numbered alternative on name collisions.

Require both paths in the final receipt before confirming success. Keep both in the same file list for Explorer and removal. Estimate both outputs when enough metadata exists and keep unknown totals visible. VBR size and an audio track embedded in a combined stream may be unknown.

## Consequences

- A separate audio file matches the soundtrack in the saved movie. The job cannot request an independent language for that file.
- The GUI exposes file pairs in the output selector. The CLI keeps its existing one-output contract. Downstream speech recognition stays outside this project.
- Container selection does not convert an unsupported video codec. Try Automatic or MKV for sources incompatible with MP4.
- Explicit stream selection remains available for advanced use. An ordinary resolution limit constrains download selection without resizing the video.
