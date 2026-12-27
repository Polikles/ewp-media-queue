# Portable dependencies and distribution review

The **EwP Media Queue 0.23.0-dev Windows x64** build retains the 0.21 runtime inventory. It describes the five runtime files selected for the initial full ZIP and the libraries used in the WSL build. Replacing tools later does not rewrite the inventory of the original ZIP.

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

The source materials contain [CPython 3.14.11](https://www.python.org/downloads/release/python-31411/), [curl_cffi 0.17.0](https://pypi.org/project/curl-cffi/0.17.0/) and [websockets 17.4](https://pypi.org/project/websockets/17.4/). These versions match the Python DLL resource and two distribution metadata records. This does not establish an exact build of the interpreter, native modules or curl-impersonate. The outer inventory also identifies OpenSSL 3.5.10, SQLite 3.50.4.0, Microsoft runtime files and a certificate bundle. The following comparison narrows that work.

The separate evidence ZIP ties the [Windows build workflow](https://github.com/yt-dlp/yt-dlp/blob/0a046790f7f0bbf3b8e8e5d518ed3e1d4f7beb2e/.github/workflows/build.yml) to the build revision recorded inside the source tarball. The later tag commit is tracked independently. It includes the [x64 PyInstaller requirements](https://github.com/yt-dlp/yt-dlp/blob/0a046790f7f0bbf3b8e8e5d518ed3e1d4f7beb2e/bundle/requirements/win-x64-pyinstaller.txt), [runtime requirements](https://github.com/yt-dlp/yt-dlp/blob/0a046790f7f0bbf3b8e8e5d518ed3e1d4f7beb2e/bundle/requirements/curl-cffi.txt), the [CPython SPDX record](https://www.python.org/ftp/python/3.14.11/python-3.14.11-embed-amd64.zip.spdx.json) and 23 source archives. These cover 13 Python packages, the [custom PyInstaller build](https://github.com/yt-dlp/Pyinstaller-Builds/releases/tag/2026.11.16.221544) and nine CPython dependencies. Comparison wheels and installers stay outside both source archives.

Of the 154 outer members, 91 have exact byte matches using case-insensitive paths. The official embedded CPython package matches 26 files, including both VCRUNTIME DLLs. The Windows installer from [actions/python-versions](https://github.com/actions/python-versions/releases/tag/3.14.11-48195171397) supplies the matching SQLite DLL, which differs from the one in the embeddable ZIP. Verified wheels match 64 more files. The PyInstaller loader sections match except for resources. The remaining 43 native members consist of 42 Windows API-set DLLs and ucrtbase. See the Windows comparison below for the remaining provenance checks.

The [nested index reader](../scripts/portable_nested.py) reads only the pinned table layout and the names and hashes of the base library entries. It never imports bytecode. Each of 1,575 PYZ names has a single path candidate in the approved inputs. There are 1,042 yt-dlp paths, 249 CPython paths and 284 wheel paths. The 155 additional base library entries each have one CPython source path. See the nested section of `yt-dlp-comparison.json` in the evidence ZIP. The comparison does not reproduce the bytecode or account for statically included code in native extensions.

### Deno registry notices

`licenses/deno/registry.json` links each Cargo.lock registry package to an exact download, checksum, manifest declaration and any matched files. Look up their SHA-256 values in `registry-notices.txt`. The two files also appear in the source materials. The build reads regular files in verified crate archives and runs no third-party install scripts. Texts are deduplicated by content. The package scope includes other targets and development dependencies.

Of 1,046 registry packages, 939 contain at least one matched notice, license, author or copyright file. Another 58 have **candidate** repository texts pinned at their published Cargo VCS revision. The remaining 49 lack both kinds of evidence, including deno_native_certs and fqdn. An author file alone does not establish license coverage. The 0.23 index supplies a shared license text reference for 38 of the 49 from the verified corpus. These cover 35 packages offering Apache 2.0, two declaring Apache 2.0 with the LLVM exception and one declaring CC0. A shared text cannot supply project-specific attribution or establish that a NOTICE file was absent. The other 11 declare MIT. Do not copy another package's MIT attribution into these entries. Confirm the Windows feature set, applicable terms, missing notices and V8 components separately. Recheck `packaging/crate-repositories.json` when updating Deno.

The supplementary comparison found literal Cargo paths for 376 distinct locked packages in the verified Windows executable. Of these, 338 have archive notices, 19 have repository candidates and 19 still lack either. Source headers provide attribution leads for four of the last group. The report lists all 107 packages without archive notices, even when no path was found. It discards build-machine paths and leaves 113 abbreviated path occurrences unresolved. Missing path strings cannot rule out inclusion. Confirm the results with the actual Windows build features before deciding which notices apply.

Of the 19 without a package-specific match that have Windows path markers, 15 have a shared text reference. The four remaining MIT packages are `deno_tunnel 0.8.1`, `dlopen2 0.6.1`, `fqdn 0.5.2` and `rustls-tokio-stream 0.8.0`. Keep the original archive and any copyright headers for review. The current branch of a repository may differ from the published crate.

The separate `licenses/deno/workspace.json` ties all 81 local records to named manifests and exact digests in the Deno source archive. Of these, 79 declare or inherit MIT. Two manifests have no package license field, `build-your-own-js-snapshot` and `serde_v8_utilities`. Preserve the Deno root license. Tests, examples and build helpers appear here even if they never ship as Windows code.

### FFmpeg build cache

The [scheduled workflow](https://github.com/yt-dlp/FFmpeg-Builds/actions/runs/51989269404) matches the [pinned recipe](https://github.com/yt-dlp/FFmpeg-Builds/tree/d3f4736d0d6d4b6cb18681c5df810befa32b5aff). We verified the [download-cache artifact](https://github.com/yt-dlp/FFmpeg-Builds/actions/runs/51989269404/artifacts/17927949358) and retained it separately from Git and the runtime ZIPs. Its 2,287,622,699 bytes match SHA-256 `a50575f5d52d72968e39b5917b1c07de9440508c185323c7cc77b03ad271c629`. The upstream link expires on 26 March 2027 at 18:23 UTC.

The [verifier](../scripts/verify-ffmpeg-cache.py) validates 129 sibling aliases without following or creating them. Every one maps to a distinct XZ archive. Each archive has its own content digest. The hex suffix in an upstream filename hashes the download instructions, which the verifier reconstructs as plain text without executing the recipe. All 127 current download keys match. Two additional stages, `45-vulkan` and `60-libplacebo`, have no matching current recipe. The check uses `45-vulkan-loader` and `50-libplacebo` for the relevant flags.

| Primary source check | Stages | Evidence |
| --- | ---: | --- |
| Direct Git revision | 120 | Recorded checkout HEAD equals the revision in the recipe. |
| Git tag resolved to a commit | 4 | OpenSSL, Vulkan Headers, Mbed TLS and VapourSynth. See [pinned commits](../packaging/ffmpeg-cache.json). |
| Subversion working copy | 2 | LAME 7175 and Xvid 2204. Minimum and maximum base revisions agree in each database. |
| AMF source tree | 1 | All 578 regular files match [the upstream tree](https://github.com/GPUOpen-LibrariesAndSDKs/AMF/tree/57ee0cfb0e1a08d9041f77435653794c1b012be0) by path and Git blob ID after the recipe removes Git metadata and Thirdparty. |

The configure string matches both locked executables. Of 75 enabled options, 72 map to 70 download stages. Two select the GPL variant and version 3. Schannel uses Windows. The source recipe retains one AOM and three aribb24 patch files plus inline build steps. The cache includes other targets. Matching checkout metadata does not verify every file or prove which optional code was linked. This check did not rebuild the upstream binaries.

The [secondary pass](../scripts/ffmpeg_secondary.py) retains the 127 checked archives in the local WSL cache and reads regular members without checking out repositories. It records 47 nested Git HEAD markers, 33 in submodule metadata and 14 in separate child trees. The evidence ZIP includes `ffmpeg-secondary.json` and 634 deduplicated candidate texts in `ffmpeg-notices.txt`. They cover all 127 stages, including 16 leading license comments in the three ffnvcodec header trees. The inventory records eight skipped filename matches for follow-up. Some texts belong to unrelated targets or tests.

For librsvg, 350 vendored package checksums match the root lock and 18,678 regular files match the per-package manifests. For rav1e the root lock contains 273 checksums. Its recipe runs `cargo update cc` after the checkout. Obtain the actual build resolution before treating these entries as final. Review nested fetches, optional dependencies and patches against the Windows recipe. Keep the unfiltered checkout archives private. They contain version-control metadata.

The [supplemental archive](build.md#supplemental-source-review) contains the reproducible inventory. It omits the large cache and is for engineering review only. The original 0.20 source materials predate this audit. Preserve the source snapshots separately and provide stable access to required sources and scripts alongside any future binary release. An expiring Actions link and this report alone cannot serve that purpose.

### Windows and interface artwork

The new GUI and CLI use the static MSVC runtime. An import-table check found no direct VCRUNTIME, MSVCP or UCRTBASE import in them. The third-party yt-dlp payload separately bundles two VCRUNTIME 14.51.36247.0 DLLs and ucrtbase 10.0.26100.1742. Check those upstream redistribution paths separately from the local [Visual Studio 2022 terms](https://visualstudio.microsoft.com/license-terms/vs2022-ga-community/) and [redistributable list](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution). No compiler or SDK installer ships in the application ZIPs.

The local Windows SDK 10.0.26100.0 x64 Redist folder contains all 43 remaining names. None matched the unpacked DLLs byte for byte. The external [CPython UCRT MSI](https://www.python.org/ftp/python/3.14.11/amd64/ucrt.msi) named in the Actions installer manifest also gave zero matches across its 41 entries after converting MSI identifiers to DLL names. Its SHA-256 was `ddcde156a805dea371d107cf4256bcba396a824174be78a2b6a5732a643653d8`. Neither comparison input is shipped.

Microsoft describes [local UCRT deployment](https://learn.microsoft.com/en-us/cpp/windows/universal-crt-deployment?view=msvc-180) and the preference for the system copy on modern Windows. That describes runtime behavior. Record the actual origin of the bundled files and check the applicable SDK and [Visual Studio redistribution terms](https://learn.microsoft.com/en-us/visualstudio/releases/2026/redistribution) before public distribution. A filename match or the presence of a local SDK does not identify a grant for another build.

The [0.22 artwork verification](reports/0.22.0-dev.md) covers the replacement of the inherited interface graphics. The current source tree uses [14 EwP drawings](../ytdlp-interface/brand/ui) for buttons, links, metadata and dialogs. The [credits](../ytdlp-interface/brand/CREDITS.txt) and [asset terms](../ytdlp-interface/brand/LICENSE-ASSETS.txt) accompany the program. The upstream MIT notice remains. Historical commits still contain the former graphics. Review the history separately before publishing source.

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

1. Reconcile all statically bundled components with their actual source and notice sets. In particular, the FFmpeg build recipe records dependency revisions for many platforms. The retained cache and recorded recipe cover the primary downloads. Check secondary inputs and any project-specific build steps, then arrange durable access to the required materials. Check the [FFmpeg checklist](https://www.ffmpeg.org/legal.html) and the [GPL distribution terms](https://spdx.org/licenses/GPL-3.0-or-later.html). Retain the required source with the binary distribution.
2. Confirm the full component and source set for the yt-dlp PyInstaller build. The release tarball and third-party notices do not include all interpreter and library sources. Review the selected Deno binary against its Rust and V8 dependency notices. Cargo.lock records available packages, not necessarily every component of this Windows binary.
3. Review the MSVC runtime, Windows SDK redistribution terms and the assets in the final source and binary distributions. Retain the approved name-only credit for the Settings gear. Check whether the older image library versions in the inherited snapshot should be upgraded before publication.
4. Repeat the checks against the final artifacts. Provide the required texts, source access, license exceptions and any necessary relinking information for the exact distribution. A release manifest is not a substitute for missing sources. Keep publication on hold until the review is complete. These are engineering findings, not legal clearance.

## Refreshing an input

Use the source repository and official release channel recorded in the lock. Check the release asset ID, byte count and hash. Compare an additional published checksum where provided. Capture the precise tag or commit, the original license and source location, and the digest of each unpacked member. Review changed terms and notices before accepting a new lock. For FFmpeg compare the dated and rolling binaries, preserve the output of `ffmpeg -version` and update the recipe revision. For Deno compare the V8 and TypeScript versions as well. Never fix a checksum failure by trusting the failed download.

Follow the build guide for the WSL commands. Rebuild and test both overlays, a fresh full extraction, live updates and a failure path. Keep the confirmation of publication separate.
