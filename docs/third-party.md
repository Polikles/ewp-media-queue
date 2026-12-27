# Portable dependencies and distribution review

This inventory covers **EwP Media Queue 0.20.0-dev for Windows x64**. It describes the five runtime files selected for the initial full ZIP and the libraries used in the WSL build. Replacing tools later does not rewrite the inventory of the original ZIP.

## What to inspect

- `THIRD-PARTY.txt` describes the software and credits. `licenses/` contains the license texts extracted from the reviewed inputs and notices for the font and brand.
- `licenses/PROVENANCE-<mode>.json` lists upstream inputs, versions, URLs, release asset IDs where available, sizes and SHA-256 digests. The files section ties each shipped runtime file to its input, member path and final digest. The two overlays preserve installed tools outside their own manifest.
- `SHA256SUMS` covers every entry except itself. Compare it immediately after extraction. Keep the original ZIP when applying an overlay. A digest distributed inside the same archive checks contents, not publisher identity.
- The companion `-source-materials.zip` contains the unmodified upstream release or source archives, the FFmpeg recipe and configuration, the original development archive, GUI patches, selected notices and the complete lock. It is an engineering collection for this revision. It is **not a certification of complete corresponding source**.

## Dependency index

Open `dependency-review.json` in the source materials ZIP to trace an upstream declaration. The index is generated from verified source inputs without running the build recipes.

- `yt-dlp` preserves the project name, license label, source URL and platform note from each entry in the bundled executable notices. Respect the platform notes when checking Windows.
- `ffmpeg.enabled` lists the actual configure switches from the executable. `ffmpeg.recipes` lists the repositories and revisions declared in the recipe snapshot, including other platforms. Check tags against immutable revisions and inspect the supplied scripts and patches.
- `deno` records versions and registry checksums from the release Cargo.lock. Registry links point to the named crate version. Check the Windows target and enabled features before drawing conclusions about linkage.

The index includes possible development and platform dependencies. It cannot establish the exact linked set or fulfill source distribution obligations on its own.

## Evidence from the selected files

### Windows Python executable

The packager reads the pinned yt-dlp PyInstaller table without running its code. The full ZIP contains `licenses/yt-dlp/bundle.json` with 154 outer records, sizes and SHA-256 digests of the unpacked members. It checks the bundled aggregate notice against the upstream text after normalizing CRLF. Two additional license files are copied verbatim from the executable. The source archive includes the same inventory and notices.

The source materials contain [CPython 3.14.11](https://www.python.org/downloads/release/python-31411/), [curl_cffi 0.17.0](https://pypi.org/project/curl-cffi/0.17.0/) and [websockets 17.4](https://pypi.org/project/websockets/17.4/). These versions match the Python DLL resource and two distribution metadata records. This does not establish an exact build of the interpreter, native modules or curl-impersonate. The outer inventory also identifies OpenSSL 3.5.10, SQLite 3.50.4.0, Microsoft runtime files and a certificate bundle. Inspect nested Python modules, native libraries and the bootloader before distribution.

### Deno registry notices

`licenses/deno/registry.json` links each Cargo.lock registry package to an exact download, checksum, manifest declaration and any matched files. Look up their SHA-256 values in `registry-notices.txt`. The two files also appear in the source materials. The build reads regular files in verified crate archives and runs no third-party install scripts. Texts are deduplicated by content. The package scope includes other targets and development dependencies.

Of 1,046 registry packages, 939 contain at least one matched notice, license, author or copyright file. Another 58 have **candidate** repository texts pinned at their published Cargo VCS revision. The remaining 49 lack both kinds of evidence, including deno_native_certs and fqdn. An author file alone does not establish license coverage. Confirm the Windows feature set, applicable terms, missing texts, V8 components and the 81 workspace records separately. Recheck `packaging/crate-repositories.json` when updating Deno.

### FFmpeg build cache

The [scheduled workflow](https://github.com/yt-dlp/FFmpeg-Builds/actions/runs/51989269404) matches the recipe commit for the dated release. The [download-cache artifact](https://github.com/yt-dlp/FFmpeg-Builds/actions/runs/51989269404/artifacts/17927949358) is a lead for locating original dependency snapshots. Its recorded expiry is 26 March 2027 at 18:23 UTC. The artifact has **not** been retrieved or included. Do not rely on an expiring Actions link for ongoing source access.

The source materials include `ffmpeg-cache.json` with the original metadata and digest. From the checkout, run `python3 -B scripts/verify-ffmpeg-cache.py /path/to/download-cache.zip` in WSL. It checks the recorded length, SHA-256 and recipe before reading the inner tar stream without extraction. Compare the resulting list against the enabled codecs, library patches and build scripts. Preserve the required source separately with any release.

### Windows and inherited artwork

The new GUI and CLI use the static MSVC runtime. An import-table check found no direct VCRUNTIME, MSVCP or UCRTBASE import in them. The third-party yt-dlp payload separately bundles two VCRUNTIME 14.51.36247.0 DLLs and ucrtbase 10.0.26100.1742. Check those upstream redistribution paths separately from the local [Visual Studio 2022 terms](https://visualstudio.microsoft.com/license-terms/vs2022-ga-community/) and [redistributable list](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution). No compiler or SDK installer ships in the application ZIPs.

All 37 remaining image arrays in `icons.hpp` and `msgbox_icons.hpp` match the [fork baseline](https://github.com/ErrorFlynn/ytdlp-interface/tree/35cf9a45333207ea0590119546f74557a305f24c/ytdlp-interface) byte for byte. Of these, 31 were found as whole byte sequences in the GUI executable. These inherited icons are separate from the EwP artwork. The upstream MIT notice is retained. The PNG software field alone cannot identify the original rights holders. Reconcile any separate icon terms before release.

## Runtime origins

| File | Selected upstream input | License and source evidence |
| --- | --- | --- |
| yt-dlp.exe | [Stable 2026.12.12](https://github.com/yt-dlp/yt-dlp/releases/tag/2026.12.12) | The Windows executable is a GPL-3.0-or-later combined build. Include the project's Unlicense, [bundled notices](https://github.com/yt-dlp/yt-dlp/blob/2026.12.12/THIRD_PARTY_LICENSES.txt), GPL text and release source tarball. The [upstream distinction](https://github.com/yt-dlp/yt-dlp#licensing) matters when distributing the EXE. |
| ffmpeg.exe, ffprobe.exe | [Dated static GPL x64 build](https://github.com/yt-dlp/FFmpeg-Builds/releases/tag/autobuild-2026-12-26-18-48) | Both reported `N-130957-gd1fe912794-20261226`. The build enables GPL and version 3. Retain the GPL text, [FFmpeg sources](https://github.com/FFmpeg/FFmpeg/tree/d1fe9127943b4556c4b08a9da66933394a913e57), [build scripts](https://github.com/yt-dlp/FFmpeg-Builds/tree/d3f4736d0d6d4b6cb18681c5df810befa32b5aff), configuration and dependency review. |
| deno.exe | [Deno 2.9.10](https://github.com/denoland/deno/releases/tag/v2.9.10), Windows x86_64 MSVC | Include the [Deno MIT text](https://github.com/denoland/deno/blob/v2.9.10/LICENSE.md) and Deno sources. Additional notices cover the reported V8 15.8.62.23 and TypeScript 6.0.3, the Rust binding from Cargo.lock, node types, Undici and WebGPU. |
| 7z.dll | [Official 7-Zip 26.06](https://github.com/ip7z/7zip/releases/tag/26.06), x64 installer | Extract the DLL and the [original license](https://www.7-zip.org/license.txt) without running the installer. Preserve LGPL 2.1 or later, the unRAR restriction on the applicable code and both BSD notices. Retain the matching source tarball. The shared library remains replaceable. |

The updater uses the latest eligible release. The packager uses reviewed assets. The two FFmpeg ZIPs observed on 27 December 2026 had different filenames and container hashes. The extracted FFmpeg and FFprobe executables matched byte for byte. Only the dated download is allowed for packaging. No Nightly engine, ffplay, installer, personal account information or media is included in the Windows ZIP.

## Application libraries and boundaries

The application code retains the original ErrorFlynn MIT notice. This software is based in part on the work of the Independent JPEG Group. Library notices include Nana 1.8 (custom, Boost 1.0), libjpeg-turbo 3.1.2 (IJG and associated terms), libpng 1.6.37, zlib 1.2.5 and nlohmann JSON 3.12.0 (MIT). The fork retains the existing EwP visual asset terms separately. They do not restrict third-party software.

The historical [development snapshot](https://github.com/ErrorFlynn/ytdlp-interface/tree/35cf9a45333207ea0590119546f74557a305f24c) contains an older bit7z 3.1.3 tree with GPL v2 or later notices. It is present as source in the inherited archive and is **excluded from the current build**. Never reuse old object files or libraries. The WSL builder selects the Nana, JPEG and PNG trees, including zlib. It verifies the parent archive hash. The snapshot is the immediate source of those libraries. A customized tree must not be described as a pristine official upstream release.

The WSL build uses [unmodified bit7z 4.1.0](https://github.com/rikyoz/bit7z/tree/c81c6c1cbf44e148cd4b06f4bb69d7ea1e299742) with the pinned 7-Zip headers. Preserve the [Mozilla Public License 2.0](https://www.mozilla.org/en-US/MPL/2.0/) and the source location for its covered files. Retain the exact source archive alongside any future publication. Previous local binaries were built with a different library. Do not redistribute them using this release's notices.

## What remains before public distribution

1. Reconcile all statically bundled components with their actual source and notice sets. In particular, the FFmpeg build recipe records dependency revisions for many platforms. The recipe and FFmpeg core alone do not prove availability of every linked codec source, modification, build tool and script needed to reproduce this build. Check the [FFmpeg checklist](https://www.ffmpeg.org/legal.html) and the [GPL distribution terms](https://spdx.org/licenses/GPL-3.0-or-later.html). Retain the required source with the binary distribution.
2. Confirm the full component and source set for the yt-dlp PyInstaller build. The release tarball and third-party notices do not include all interpreter and library sources. Review the selected Deno binary against its Rust and V8 dependency notices. Cargo.lock records available packages, not necessarily every component of this Windows binary.
3. Review the MSVC runtime, Windows SDK redistribution terms and any third-party resources embedded in the inherited GUI. Retain the approved name-only credit for the Settings gear. Check whether the older image library versions in the inherited snapshot should be upgraded before publication.
4. Repeat the checks against the final artifacts. Provide the required texts, source access, license exceptions and any necessary relinking information for the exact distribution. A release manifest is not a substitute for missing sources. Keep publication on hold until the review is complete. These are engineering findings, not legal clearance.

## Refreshing an input

Use the source repository and official release channel recorded in the lock. Check the release asset ID, byte count and hash. Compare an additional published checksum where provided. Capture the precise tag or commit, the original license and source location, and the digest of each unpacked member. Review changed terms and notices before accepting a new lock. For FFmpeg compare the dated and rolling binaries, preserve the output of `ffmpeg -version` and update the recipe revision. For Deno compare the V8 and TypeScript versions as well. Never fix a checksum failure by trusting the failed download.

Follow the build guide for the WSL commands. Rebuild and test both overlays, a fresh full extraction, live updates and a failure path. Keep the confirmation of publication separate.
