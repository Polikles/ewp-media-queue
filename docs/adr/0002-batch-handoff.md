# ADR 0002 · Separate interactive queues from recurring batches

Status: Accepted.

## Context

A person may select individual playlist videos, edit destinations and retry failed jobs in the GUI. A periodic caller needs stable per-URL results without launching a window or editing that person's queue. Different media URLs can have identical file basenames and extractor IDs.

## Decision

Share a UTF-8 URL parser and plain-text interchange. Keep playlist selection and per-row options in the GUI. A separate Windows console program runs a single media URL or a sequential batch with one mode and destination. Use the same portable engine and original-audio extension. Preserve direct access to yt-dlp for other options.

Provide an offline plan, a JSON Lines result stream and an optional TXT list of exact successful URLs. Use a URL-derived key in filenames to distinguish sources with the same basename. Append success only after yt-dlp exits successfully and the final path exists. Keep the scheduling and downstream acknowledgement logic outside this program.

Strict validation rejects duplicate URLs by default. From 0.19 a caller may use `--skip-duplicates` to process just the first occurrence. Every later occurrence gets an indexed skipped result even after a failure. The persistent success list remains a separate opt-in check.

## Consequences

A successful URL can be skipped on later runs without querying its host. The list is readable by either front end and can be edited. A changed URL counts as new. Separate success lists are needed for different modes and destinations. Use a single writer. A list can contain sensitive URLs and cannot establish downstream success.

An alternative was to use the native yt-dlp archive. Its extractor and ID keys can coincide for distinct direct media links. Another option was to let a scheduled process modify the GUI queue. That would couple unattended jobs to interactive state and recovery. The [CLI contract](../cli.md) documents the chosen boundary.
