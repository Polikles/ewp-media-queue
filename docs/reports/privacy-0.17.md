# Privacy review · 0.17.0-dev

**Conclusion.** No built-in analytics, account requirement, usage upload or remote crash reporter was identified in the reviewed fork. The app can contact the network before the first download. Media links, diagnostics, paths and backups are sensitive. This is a source review and a sampled Windows test, not a guarantee about every third-party tool, plug-in or operating system service.

## Connections by trigger

| Action | Data and destination | Control |
| --- | --- | --- |
| Start the GUI | Default release check with GitHub for yt-dlp. A local version probe can run independently. | Disable **Check yt-dlp at startup** for manual checks. |
| Restore jobs | Cached rows and icons use local state. Pending inspection can query the source. | Close the app after inspections finish when a quiet restart matters. |
| Add links, import a backup or review a playlist | yt-dlp requests metadata and formats from the source and its providers. A link can reveal access to an unlisted recording. | Use trusted input. An idle job can already have been inspected. |
| Open formats or use optional integrations | Thumbnail hosts, SponsorBlock, a configured proxy, browser cookies, custom plugins or an external downloader may be involved. | Review the individual options and yt-dlp configuration. |
| Run a transfer | The source, delivery networks and segments receive requests. Outbound traffic also includes transport acknowledgments. | Compare active and idle processes following [the user guide](../guide.md#why-does-a-download-send-data). Adapter totals alone cannot identify content. |
| Open Updates or install a tool | GitHub release API and asset servers. The optional credential is used only for the FFmpeg and Deno metadata calls. | Leave the token blank where possible. Installation requires a click. Disabling the startup check does not disable this page. |
| Run the wrapper | Help, version and planning work locally. A real job starts the adjacent yt-dlp and can contact the source. | Use [offline planning](../cli.md) before running a batch. |
| View the project website | Fonts, scripts, artwork and illustrations are local to the site. The theme preference uses session storage. | No analytics script or external font request. A future host will still receive normal web requests. External links leave the site. |

## Storage and disclosure

- Portable settings and retained jobs live in `ewp-media-queue.json` and `unfinished_qitems`. A read-only folder can redirect settings to Windows roaming data. Migration can read older local or roaming settings. Check the original separately. The application ignores the old token field and preserves the original migration source.
- Treat old queue JSON, TXT exports, `.ewpq`, CLI success lists, JSON Lines, console output, custom arguments, proxy settings, cookie paths and debug logs as private. They are ordinary local files or text. Do not attach raw examples to issues. Redact full URLs including query strings, media titles, filenames, account identifiers and profile paths.
- A session-only GitHub token is still present in process memory. Local command lines and temporary output receipts can disclose links or paths to other local diagnostic tools. An abnormal exit can leave working files. The clipboard and browser profile are outside the queue's control.
- The GUI can use user yt-dlp settings, cookies and plugin directories. The CLI starts with `--ignore-config` and `--no-plugin-dirs` and explicitly adds its packaged plugin for original-first audio. Do not treat either executable as a sandbox.

## Evidence

On the extracted full archive, `scripts/test-privacy.py` sampled an external TCP connection to port 443 on default startup. No TCP connection was sampled on startup with that check disabled or when restoring the already inspected fixture. During inspection only the local test server appeared. Six synthetic responses covered success, 401, 403, 404, 410 and 429. A synthetic legacy token was absent from newly written settings and the old file stayed byte-identical. No private source was needed.

The local Git scan at app `e6e672d` and operations `550f013` examined 1,283 and 85 distinct text blobs respectively reachable from HEAD. It looked for the supplied private video identifiers, the local profile path, token and key patterns, HTTP credentials and URL examples. No supplied video identifiers or matching secrets were found. Generic URL hits included fictional playlist examples. Binary history was excluded from this text scan. The [package checks](0.17.0-dev.md) separately inspected the current ZIP manifests and user-visible examples. New ignore rules cover portable state, private backups, cookies, debug logs and partial files. Arbitrarily named TXT files remain the operator's responsibility.

Sampling can miss short connections, DNS, UDP and other processes. The test did not decrypt traffic, inspect browser accounts, audit OS crash collection or exercise every third-party component. Before any push, repeat the scan on the exact refs to be shared, inspect binary assets and confirm repository visibility. See the [security review](security-0.17.md).
