# ADR 0008 · Preserve a complete portable ZIP and verify companion updates

Status: Accepted for local builds. Extends [ADR 0001](0001-portable-fork.md) and [ADR 0003](0003-network-and-diagnostics.md).

The 0.18 build extends the original decision with [input verification and recovery](0009-verified-distribution.md).

The 1.0.0 [package decision](0011-one-windows-package.md) supersedes the earlier download choices below.

## Context

The full ZIP was about 211 MB. The two FFmpeg tools accounted for about 140 MB compressed. The GUI and CLI must work from an extracted folder on Windows x64, including on machines without WSL, Python or an installed media toolkit. An operating system account can also run the CLI unattended. Replacing a tool in a shared location must be an explicit operation.

## Decision

Keep a standard Deflate ZIP containing both executables, the plugin and all five runtime files. Use the existing WSL archiver for stronger compression when available. Retain the small app-only ZIP for upgrades. Verify the archive against the inclusion list and local inputs. Keep the website outside both packages.

Require an explicit action for installing yt-dlp, FFmpeg or Deno. Match the repository and release metadata before installing companion tools. Check the staged archive size and SHA-256 digest, extract only requested names in a fresh directory on the destination volume and replace files individually. Keep the manual app upgrade path independent.

## Consequences

The [measurement](../reports/0.17.0-dev.md#portable-size-experiment) supports a smaller ZIP with unchanged runtime scope. A solid 7z is smaller still but requires a compatible extractor. Local compression takes additional time and temporary space.

GitHub metadata and assets share a trust boundary. Releases without suitable metadata are unavailable through the updater. The installer uses memory for one archive, capped at 384 MiB. A multi-file update can be interrupted between replacements. Keep a backup and close independent CLI jobs. Release provenance and redistribution checks remain separate. See the [security review](../reports/security-0.17.md).
