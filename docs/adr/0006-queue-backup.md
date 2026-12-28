# ADR 0006 · Back up the interactive queue independently of the runtime

Accepted for the local Windows preview.

The 1.0.0 [package decision](0011-one-windows-package.md) supersedes the earlier download choices below.

## Context

A stopped course queue can contain dozens of links with different formats, languages and destination folders. [ADR 0002](0002-batch-handoff.md) established TXT for URL exchange with automated callers. Upgrades also need to preserve GUI choices and avoid downgrading independently updated tools.

## Decision

Keep TXT and the CLI contract unchanged. Use a separate UTF-8 JSON document with type `ewp-media-queue`, version 1 and an ordered `items` array. Use the extension `.ewpq`. [The schema and validation code](../../ytdlp-interface/queue_backup.hpp) allow up to 1,000 jobs and 32 MiB. Share the output mode names with local settings. Resolve relative destinations against the exporting installation.

Export and import while idle. Validate the entire document before staging it. Ask before including custom arguments and disable them on import. Do not copy cookies, command history, temporary download URLs from metadata or file deletion records. Treat backups as private and accept only trusted files. Imported destinations and arguments need review.

On confirmation append new links in source order. The existing queue wins on identical URLs. Reinspect unfinished sources, retain failed rows for manual retry and record completed rows as history without permission to manipulate their files. A separate start request is required for transfers. Display measured output bytes after local verification and keep the remaining-space estimate independent.

## Local completion records (0.14)

Keep verified jobs in the local queue by default. Write the measured size, recorded format, file identities and completed state to the job record before the UI handles success. Retain the existing explicit opt-in for removing completed entries. Respect legacy omission markers and previous removals. Never discover historical files by scanning a destination. An imported backup has no local file identities and cannot grant file operations. A local queue can retain sensitive paths and source metadata until the user removes those entries.

## Consequences

The application can recover its unfinished work from a copied portable folder even if the previous release cannot export an interactive backup. The optional app-only archive leaves the runtime, settings and queue files in that folder intact. Keep the original folder as a rollback copy. A queue backup is independent of the global settings, binaries, actual media and temporary files. Reinspection can contact the source and find different stream availability.
