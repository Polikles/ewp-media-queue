# ADR 0001 · Maintain an independent Windows fork

Status: Accepted.

## Context

The upstream Windows application provides a mature queue, format selection and yt-dlp integration. The local workflow also needs independent edits, explicit starts, playlist choices, predictable recovery and an engine usable by other tools.

## Decision

Maintain EwP Media Queue as a fork of [ErrorFlynn/ytdlp-interface at 35cf9a4](https://github.com/ErrorFlynn/ytdlp-interface/commit/35cf9a4). Retain its license and source layout. Give the app its own displayed name, executable names, settings file, package prefix and development version. Build Windows x64 artifacts in WSL and run those artifacts directly on Windows.

Ship standalone yt-dlp beside the application. Check the selected release channel on demand or optionally at startup. Installation requires an explicit action and idle GUI jobs. Verify the official asset, size, SHA-256 digest and reported version before replacing the target. Keep application upgrades manual.

## Consequences

The application can be updated independently of yt-dlp. Users can run the engine without either front end. The digest and release asset share a provider. There is no independent signature verification. Earlier settings in the same portable folder are copied once. Back up the shared queue files before trying an older version.
