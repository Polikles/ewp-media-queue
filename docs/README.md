# EwP Media Queue documentation

## Use the application

- [English guide](guide.md) and [Polska instrukcja](pl/guide.md) cover installation, migration, GUI controls, lists, single and repeated downloads, and updates.
- [CLI contract](cli.md) covers arguments, JSON Lines, exit codes and retry semantics.
- [Fork overview](../README.md) compares this project with [ErrorFlynn/ytdlp-interface](https://github.com/ErrorFlynn/ytdlp-interface). The [development changelog](CHANGELOG.md) summarizes each milestone. The [detailed changelog](../CHANGELOG.md) lists individual changes. Preserve the [MIT notice](../LICENSE).

## Maintain the fork

- [Architecture and scope](architecture.md) maps responsibilities and private local data.
- [ADR 0001](adr/0001-portable-fork.md) records the Windows fork and engine boundary.
- [ADR 0002](adr/0002-batch-handoff.md) records TXT interchange, CLI outcomes and the external pipeline boundary.
- [ADR 0003](adr/0003-network-and-diagnostics.md) describes network access, session credentials and failure categories.
- [ADR 0004](adr/0004-queue-display.md) covers the queue display, folder grouping and staged edits.
- [ADR 0005](adr/0005-video-and-audio.md) explains how one GUI job saves video and separate audio.
- [ADR 0006](adr/0006-queue-backup.md) covers private queue backups, status recovery and portable upgrades.
- [ADR 0007](adr/0007-interface-language.md) covers startup localization and translated controls.
- [ADR 0008](adr/0008-portable-tools.md) covers the portable ZIP and companion tool updates.
- [ADR 0009](adr/0009-verified-distribution.md) covers verified inputs, overlays and tool recovery.
- [ADR 0010](adr/0010-source-evidence.md) explains why review archives remain separate from the portable download.
- [ADR 0011](adr/0011-one-windows-package.md) selects one Windows package for setup and upgrades.
- [Tool sources and licenses](third-party.md) lists the official releases. The [0.23 dependency review](reports/0.23-dependencies.md) preserves the detailed findings for the full ZIP.
- [1.0.0 post-publication review](reports/1.0.0-publication.md) records the live site, download, Windows queue, tools and privacy checks.
- [1.0.0 release verification](reports/1.0.0.md) covers the single Windows archive, digest, live setup, upgrade, website and privacy checks.
- [0.24.0-dev verification report](reports/0.24.0-dev.md) covers online setup from an empty folder, source archives, upgrades and package hashes.
- [0.23.0-dev verification report](reports/0.23.0-dev.md) covers the secondary FFmpeg inputs, nested Python modules, Deno manifests, Windows tests and five archive digests.
- [0.22.0-dev verification report](reports/0.22.0-dev.md) covers the new interface icons, JSON viewer fix and Windows checks from 100% to 300%.
- [0.21.0-dev verification report](reports/0.21.0-dev.md) covers the FFmpeg source comparison, Python and Deno checks, live captions, upgrade tests and five archive digests.
- [0.20.0-dev verification report](reports/0.20.0-dev.md) records the local site review, dependency evidence, upgrade tests, privacy checks and package hashes.
- [0.19.0-dev verification report](reports/0.19.0-dev.md) covers the four upstream commits, repeat handling, website checks and package hashes.
- [0.18.0-dev verification report](reports/0.18.0-dev.md) records real release installations, file locks, recovery and package hashes.
- [Website build and publication](pages.md) covers local previews and the separate deployment of the [English](https://polikles.github.io/ewp-media-queue/) and [Polish](https://polikles.github.io/ewp-media-queue/pl.html) pages.
- [Build and packaging](build.md) and [acceptance procedures](testing.md) cover WSL and Windows respectively.
- [0.17.0-dev verification report](reports/0.17.0-dev.md) covers scaling, compression, tests and documentation.
- [Privacy review](reports/privacy-0.17.md) maps network triggers, sensitive local files and history checks.
- [Security review](reports/security-0.17.md) records changes, retests and open distribution checks.
- [0.16.0-dev verification report](reports/0.16.0-dev.md) covers menus, portable upgrades and packaged guides.
- [0.15.0-dev verification report](reports/0.15.0-dev.md) covers interface translation and settings help.
- [0.14.0-dev verification report](reports/0.14.0-dev.md) covers local history, blocked edits, stream stages, size correction and TCP observations.
- [0.13.0-dev verification report](reports/0.13.0-dev.md) covers 77-row queues, overlapping transfers, measured sizes, upgrades, held jobs and Windows cache locks.
- [0.12.0-dev verification report](reports/0.12.0-dev.md) covers Windows link drops, playlist loading, queue counts, resolution settings and portable checks.
- [0.11.0-dev verification report](reports/0.11.0-dev.md) covers inspection, file pairs, a 2160p cap on 1080p media, subtitle grouping and portable checks.
- [0.10.0-dev verification report](reports/0.10.0-dev.md) covers button readability, launcher artwork, Shell links and portable checks.
- [0.9.0-dev verification report](reports/0.9.0-dev.md) covers queue editing, grouped destinations, Windows media transfers and package checks.
- [0.8.0-dev verification report](reports/0.8.0-dev.md) covers standalone CLI help, network observations, credential migration and diagnostics.
- [0.7.0-dev verification report](reports/0.7.0-dev.md) records the package, tests, limitations and digests.

Update both user guides with each workflow change. Record decisions separately from observations. Keep release evidence reproducible without private URLs, user paths or credentials. Add screenshots only after the visual design is approved.
