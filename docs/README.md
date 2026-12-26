# EwP Media Queue documentation

## Use the application

- [English guide](guide.md) and [Polska instrukcja](pl/guide.md) cover installation, migration, GUI controls, lists, single and repeated downloads, and updates.
- [CLI contract](cli.md) covers arguments, JSON Lines, exit codes and retry semantics.
- [Fork overview](../README.md) compares this project with [ErrorFlynn/ytdlp-interface](https://github.com/ErrorFlynn/ytdlp-interface). The [changelog](../CHANGELOG.md) tracks releases from the [upstream baseline](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a4). Preserve the [MIT notice](../LICENSE).

## Maintain the fork

- [Architecture and scope](architecture.md) maps responsibilities and private local data.
- [ADR 0001](adr/0001-portable-fork.md) records the Windows fork and engine boundary.
- [ADR 0002](adr/0002-batch-handoff.md) records TXT interchange, CLI outcomes and the external pipeline boundary.
- [ADR 0003](adr/0003-network-and-diagnostics.md) describes network access, session credentials and failure categories.
- [ADR 0004](adr/0004-queue-display.md) covers the queue display, folder grouping and staged edits.
- [ADR 0005](adr/0005-video-and-audio.md) explains how one GUI job saves video and separate audio.
- [ADR 0006](adr/0006-queue-backup.md) covers private queue backups, status recovery and portable upgrades.
- [Build and packaging](build.md) and [acceptance procedures](testing.md) cover WSL and Windows respectively.
- [0.14.0-dev verification report](reports/0.14.0-dev.md) covers local history, blocked edits, stream stages, size correction and TCP observations.
- [0.13.0-dev verification report](reports/0.13.0-dev.md) covers 77-row queues, overlapping transfers, measured sizes, upgrades, held jobs and Windows cache locks.
- [0.12.0-dev verification report](reports/0.12.0-dev.md) covers Windows link drops, playlist loading, queue counts, resolution settings and portable checks.
- [0.11.0-dev verification report](reports/0.11.0-dev.md) covers inspection, file pairs, a 2160p cap on 1080p media, subtitle grouping and portable checks.
- [0.10.0-dev verification report](reports/0.10.0-dev.md) covers button readability, launcher artwork, Shell links and portable checks.
- [0.9.0-dev verification report](reports/0.9.0-dev.md) covers queue editing, grouped destinations, Windows media transfers and package checks.
- [0.8.0-dev verification report](reports/0.8.0-dev.md) covers standalone CLI help, network observations, credential migration and diagnostics.
- [0.7.0-dev verification report](reports/0.7.0-dev.md) records the package, tests, limitations and digests.

Update both user guides with each workflow change. Record decisions separately from observations. Keep release evidence reproducible without private URLs, user paths or credentials. Add screenshots only after the visual design is approved.
