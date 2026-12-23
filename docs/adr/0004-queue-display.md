# ADR 0004 · Keep display groups separate from the download queue

Status: Accepted.

## Context

The same queue supplies worker callbacks, scheduling, TXT export and session recovery. A folder edit can change the visible grouping while work is in progress. Reordering those jobs would also change a later batch.

## Decision

Keep the existing job list as the source of execution order. Project a read-only list of rows from it and insert folder headers in first-seen order when grouping is enabled. Never pass a display index or folder header to a worker. Resolve edits by job key and check eligibility again after a popup or folder chooser returns.

Keep one-row output and destination edits in the table. Use a separate editor for a selection of two or more jobs. Collect only the fields explicitly changed and apply them together. A directory-only edit preserves exact stream choices. Height-only edits apply to videos. Starting downloads still requires an explicit command.

Keep infrequent controls in View and Settings. Use a local typeface and locally drawn rows so showing a cached queue adds no thumbnail requests. Leave the main icon unchanged for this iteration.

## Consequences

The grouped subtotals use the same inclusion and unknown-size rules as the full queue. Folding a group affects only visibility. Selecting a group can include hidden jobs. A change to the selection resets the draft. The detailed table remains available for technical columns and deliberate reordering. The CLI, TXT contract and media pipeline remain independent of GUI layout.
