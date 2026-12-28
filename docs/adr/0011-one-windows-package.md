# ADR 0011 · Use one Windows download for setup and upgrades

Accepted for 1.0.0. This supersedes the package choices in [ADR 0006](0006-queue-backup.md), [ADR 0008](0008-portable-tools.md), [ADR 0009](0009-verified-distribution.md) and [ADR 0010](0010-source-evidence.md). Their queue, verification, rollback and source review decisions still apply.

## Context

The [0.24 trial](../reports/0.24.0-dev.md) showed that a fresh GUI with the archive reader could install all four media executables. The complete package was about 203 MB. Shipping an additional update without the DLL required users to identify the right download and could leave an older archive reader in place.

## Decision

Use App + 7-Zip as the sole Windows package for 1.0.0. The default [build](../build.md#local-portable-test-archive) bundles the application, plugin, archive reader, guides, credits and matching library source archives. Use the same ZIP to update a closed copy of the portable folder. Remove the separate application-only target.

## Consequences

The GUI and CLI help work immediately. First-time users need internet access and three explicit installations through Settings before the complete media workflow is ready. FFprobe arrives with FFmpeg. Media tool versions can differ between installations. Upgrading the application preserves these tools, preferences and local queue data.

The full portable build remains an internal option. Before offering it as an additional release asset, repeat the [review of the bundled tools](../third-party.md#what-remains-before-public-distribution) for that build.
