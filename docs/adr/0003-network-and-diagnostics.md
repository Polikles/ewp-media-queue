# ADR 0003 · Network access and actionable failures

Status: Accepted.

## Context

A cached queue can contain unlisted media links. Opening the application should not cause extra media requests for decoration. The old queue also used a single inspection error for authentication, missing content and temporary rate limits. A scheduled caller needs to distinguish those outcomes.

## Decision

Use an embedded link icon for every source. Keep the optional yt-dlp startup check separate from inspections and explicit installation. Opening the updater may check FFmpeg and Deno. Leave public release checks available without credentials. Retain the optional FFmpeg and Deno credential only in the running process, mask its entry field and ignore earlier saved values. Do not copy the token during settings migration. Keep the source settings file intact.

Interpret the final explicit English yt-dlp error using a shared classification table. Keep the queue status `error` so restoration and explicit retry rules remain the same. Preserve engine stderr in the console and add a machine-readable category to each failed result. A 403 alone does not establish that signing in will help. A 429 should be deferred. Unrecognized errors retain a generic category.

## Download traffic

Use yt-dlp's local progress events to refine estimates. Do not fetch media separately for size checks. Outbound requests for manifests and segments and transport acknowledgments are expected during downloads. A network adapter's transmit rate cannot identify the application or its payload. The [guide](../guide.md#why-does-a-download-send-data) describes an active versus idle comparison. Keep controlled network tests separate from claims about user activity.

## Consequences

The website column loses per-site artwork. Users who set an optional token must re-enter it each session. Earlier settings or backups may still contain sensitive information. A missing or changed diagnostic can limit classification. Raw diagnostics and result URLs must be handled as private data. No automatic retries or new external error reporting services are introduced.
