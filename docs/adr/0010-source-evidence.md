# ADR 0010 · Keep source review separate from the portable download

Accepted for local preparation. Extends [ADR 0009](0009-verified-distribution.md).

The 1.0.0 [package decision](0011-one-windows-package.md) supersedes the earlier download choices below.

## Context

The dated FFmpeg release is built from a core tree, patched dependencies and scripts. Its upstream download cache covers several platforms and expires on GitHub Actions. The standalone yt-dlp and Deno executables carry additional components. A local manifest can identify a dependency without demonstrating a right to redistribute it or providing its source.

## Decision

Maintain three distinct sets of evidence for the same locked runtime.

1. Keep the application ZIP self-contained for normal use. Include its notices, file list, origin records and digests. Both small overlays keep their existing scope.
2. Keep the source materials ZIP and a separate, optional source evidence ZIP. The latter is for comparing versions, archive members and license information. Build it from [the reviewed metadata](../reports/0.23-dependencies.md#evidence-from-the-selected-files) in WSL. Keep comparison wheels and installers out of both archives.
3. Preserve the full upstream FFmpeg workflow cache outside Git. Verify its digest before parsing it. Treat aliases as data and require a unique sibling target for each. Read revision metadata without running the upstream download scripts. Preserve unknowns and distinguish extra stages from selected inputs.

From 0.24 the application ZIPs carry the bit7z and 7-Zip source archives. An empty folder with the app-7zip package can use the existing updater to fetch media tools from their publishers. Review each package against what it distributes. Keep the full ZIP available for offline setup and reproducible tool selection. Review its bundled media tools separately. A source-only release or a small ZIP does not depend on resolving the full ZIP's additional inputs.

A material change to any input requires a new comparison. Retain the previous local packages and identify new builds independently. Do not silently replace records associated with an older ZIP.

## Consequences

The application neither needs nor downloads these review materials at runtime. A reviewer can regenerate the [source inventory](../build.md#supplemental-source-review) with a prepared cache. A package path in a binary is useful positive evidence. An absent path cannot exclude a component.

Before releasing a binary, review the actual distribution, confirm required notices and publish stable source access for the covered work. The upstream Actions link is temporary. Do not publish the raw all-platform cache by default. Assess the retained inputs for relevance, redistribution terms and private build metadata first. The review ZIPs do not constitute release authorization or a written source offer.
