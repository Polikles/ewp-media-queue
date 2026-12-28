# ADR 0009 · Verify portable inputs and protect tool sets during updates

Status: Accepted for local builds. Extends [ADR 0008](0008-portable-tools.md).

The 1.0.0 [package decision](0011-one-windows-package.md) supersedes the earlier download choices below.

## Context

The earlier packager proved that the ZIP matched a chosen folder. That folder could contain unknown builds. One rolling release may represent different files tomorrow. The historical development archive also contains a GPL-licensed bit7z version. A real Windows lock on FFprobe exposed a separate issue. The updater could replace FFmpeg alone and leave mismatched tools.

## Decision

Use [reviewed inputs](../../packaging/inputs.json) for the initial ZIP. Pin release and source locations, lengths, SHA-256 values and the selected members. Check official checksum lists where supplied. Use the dated FFmpeg release for packaging. Accept a pre-existing runtime only if it matches all five reviewed files. Use the unmodified MPL 2.0 bit7z 4.1.0 tree with the selected 7-Zip headers in fresh WSL builds.

Ship a notice file, applicable license texts, an inventory specific to each package and per-file hashes. Maintain source materials separately. Keep the two small upgrades distinct so users can replace the archive reader without replacing the other tools. Preserve the manual application upgrade model.

Keep the live updater independent of the packaging lock. Verify release metadata and require a click. Check the full destination set for locks and create backups before moving any members. Roll back earlier replacements on a subsequent failure. Preserve recovery files if rollback fails. Cancellation can abort before committing the set. Once replacement starts, complete it or attempt restoration.

## Consequences

The [test report](../reports/0.18.0-dev.md) records the release identities and failure cases. Updating a tool after extraction changes the on-disk contents. The delivered inventory describes only the original archive. Hashes from the same provider do not establish independent publisher identity. A power loss or a second filesystem error can still require manual recovery.

Keep the original MIT software notice, separate branding terms and each dependency's own terms. Collecting sources and indexing declared dependencies reduces the scope of manual review. Check [the unresolved distribution requirements](../third-party.md#what-remains-before-public-distribution) before any publication.
