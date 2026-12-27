# ADR 0007 · Translate the interface at startup

Status: Implemented in 0.15.0-dev. Menu layout refined in 0.16.0-dev.

## Context

The Windows queue uses some job statuses for scheduling, retries and recovery. The detailed table shares these values with the worker code. External batch callers also compare status words. Replacing the underlying values with translated text could change behavior after an upgrade.

## Decision

Read `ui_language` from settings before constructing widgets. Use English when the setting is absent or unrecognized. Selecting Polish saves `pl`. Selecting English saves `en`. Apply the choice on the next launch so no running transfer needs to stop for a language change.

Translate labels, menus, progress descriptions and recovery messages at presentation time. Preserve engine arguments, raw logs, source titles, language names supplied by a site and the console contract. Preserve job state keys in storage and apply the status formatter to the compact view and the status column of the detailed queue. Missing translations fall back to the source string.

The popup layout uses the same private font for measurement and drawing. The WSL build applies the Nana patch in a temporary directory. Labels share a leading inset. A check or submenu arrow occupies the trailing space. Keyboard navigation and actions still belong to Nana.

## Consequences

- A language change requires closing and reopening the GUI. A theme change remains immediate.
- New labels need an English source and Polish translation, including wide strings used by Windows. Treat message fragments and file filters with care.
- Test long labels in both languages and both themes, including nested menus and disabled options. Retest restored jobs, grouped totals and the console independently.
- User guides include a small set of real dark-theme windows with synthetic examples. Recheck those illustrations when changing the controls. Both packages must carry all linked files.

See [the catalog](../../ytdlp-interface/ui_language.cpp), [display-only grouping](0004-queue-display.md), [batch handoff](0002-batch-handoff.md) and [Windows checks](../testing.md).
