# OS4 file operations and custom commands review

This review covers each assigned source under `program-os4/src/`. It records the current behavior, corrections, and target-platform checks for the issues in the earlier operations review.

## `main12.c`

- **Major, fixed.** DiskInfo releases the original path lock even if DOS cannot resolve the device name. The Workbench call requires a device lock and an acquired screen, and a borrowed public screen is unlocked only after acquisition.
- **Runtime checks.** Exercise device lookup and lock failure separately, including when Workbench has no public screen available.

## `main13.c`

- **Major, fixed.** Archive volume labels stop at the end of the string. The free-space display measures the full suffix, reserves its space when it fits, and clips the volume name to the remaining width. DOS volume information failures return zero without copying invalid information. An empty relabel value no longer indexes before its buffer.
- **Major, fixed.** Date conversion reports validity and copies the result only when DOS accepts the input. DateStamp, date selection and filetype recognition use that result.
- **Runtime checks.** Draw archive and disk labels at narrow widths, change free-space display units, test empty relabel input, and reject invalid dates and times.

## `main14.c`

- **Major, fixed.** DOS assignment expansion now requires an explicit volume or assign qualifier, checks the append result, and uses the caller's actual buffer capacity. Existence and metadata lookup fall back to the original path when primary-assignment resolution fails.
- **Major, fixed.** Assign editing keeps the original name visible when locking or expanding the current target fails. This prevents a failed lookup from presenting deletion as the default empty edit.
- **Runtime checks.** Exercise relative paths, multiple targets in an assign, append overflow, and editing or explicitly removing an existing assign.

## `main15.c`

- **Major, fixed.** Archive detection checks allocation and passes the actual number of bytes read to XAD. Workbench icon information uses the entry basename and the locked parent directory. Relabel and Delete guard the detached lister index, and file searches retain their 64-bit match offset.
- **Major, fixed.** Clock startup publishes its task handle inside the same scheduling exclusion used by the task startup protocol. Quit initializes its confirmation result even without pending preferences.
- **Runtime checks.** Open a short archive, examine icons under long drawer paths, launch detached file operations, and search past the signed 32-bit file offset range.

## `main16.c`

- **Major, fixed.** Bitmap font recognition requires a nonempty numeric size below a drawer separator. Preview uses the actual font height and an integer glyph counter. Font, screen and window cleanup handles iconified mode and allocation failures.
- **Major, fixed.** Legacy help publishes only complete records with both strings allocated and terminated. Reload frees earlier records. AmigaGuide node names are bounded and the guide path uses the same localized and fallback data lookup as startup.
- **Runtime checks.** Preview the upper byte range of a bitmap font and open help from an iconified session. Try a truncated help record, an unavailable guide and repeated help reloads.

## `main17.c`

- **Major, fixed.** ARexx validates selection subtype indices, custom-entry insertion positions, display IDs and the window geometry argument count. Buffer switching uses the first retained buffer as its origin. Requested offsets stay within the visible range even on shorter listers.
- **Major, fixed.** LoadConfig reports whether the requested configuration loaded. The configuration loader still installs defaults after a failed read.
- **Compatibility limit.** The first-node setter accepts native process addresses under its existing ARexx contract. Removing it or narrowing it to published handles requires a decision about existing scripts.
- **Runtime checks.** Exercise both listers, earlier and later buffer positions, out-of-range insertion, all four selection subtypes, five display-length arguments and incomplete geometry arguments.

## `main18.c`

- **Major, verified and extended.** The starting tree guarded DOS FIB allocation and enumeration, advanced past failed archive extraction, and distinguished incomplete file copy or deletion from a complete operation. Traversal now releases temporary archive listings as it unwinds, propagates archive enumeration errors, and stops when a joined child path cannot fit.
- **Compatibility limit.** The legacy traversal still uses the DOS FileInfoBlock for native entries. Archive entries retain their original sizes for accounting. Directory links are left in place and make a recursive copy incomplete so replacement or move cannot discard them.
- **Runtime checks.** Exercise empty and nested archives, failed nested enumeration, source and destination path overflow, skipped files, and abort after copying or deleting part of a tree.

## `main19.c`

- **Major, fixed.** Selection snapshots are sized from actual selected entries. Filetype recognition checks conversion and seek results, preserves signed relative offsets, validates the pattern before matching, and retains 64-bit results.
- **Major, fixed.** Search rejects empty, oversized and malformed encoded patterns. Whole-word searches use the supplied logical bounds and carry a preceding byte and one-byte lookahead across file reads. The viewer receives per-call results, and each string requester uses local extension state.
- **Runtime checks.** Search text, hex, case-insensitive patterns and whole words at the beginning, end and across a 32,000-byte file window. Open two viewers simultaneously and compare each viewer's line and byte markers.

## `main20.c`

- **Major, fixed.** Help reload frees each pooled record and its strings using the matching allocation lengths. Worker commands wait on an individual reply port, leaving unrelated replies with their recipients. Hotkey teardown also handles a task whose command port failed to initialize.
- **Major, integrated.** Viewer shutdown waits for active viewer tasks, and the progress worker releases its window before the main screen closes. The resource table now releases dopus.library exactly once.
- **Runtime checks.** Reload legacy help repeatedly, send unrelated general-port replies during worker messages, and close the main window with several viewers running.

## `main21.c`

- **Major, fixed.** Drive paging stops after a single wrapped scan and keeps the original position when all pages are empty. Border references are cleared before rebuilding and only initialized pairs are copied. Menu spacing is bounded and handles zero-width spaces. Gadget label clipping clears an underline whose character was clipped.
- **Runtime checks.** Start paging from an unaligned slider position. Exercise an empty drive list, border allocation failure, long gadget labels and menus wider than their padding buffer.

## `main22.c`

- **Major, fixed.** File operations accept paths without attached listers, check the operation pool, and compare filesystem locks when rejecting recursive self-copies. CheckFit checks the DOS info query and block size before using it, and computes direct file and aggregate block totals in 64 bits.
- **Major, fixed.** Directory overwrite stages the new tree on the destination volume before trying to replace the existing one. A failed transfer leaves the prior destination in place. If commit fails after backing it up, the code tries to restore it. If restoration fails, the staging directory retains the previous tree under `previous`. Cross-volume moves start deleting source entries only after the new tree is committed. A source cleanup failure leaves the committed destination available.
- **Major, fixed.** Encryption uses staged file replacement and treats a negative copy result as abort. Destination lister updates use the destination pane and avoid size updates for rejected entries.
- **Runtime checks.** Move and copy across volumes with competing names, aliases, interrupted writes, and failed final renames. Check both panes and available space on large volumes and with incomplete scans.

## `custom.c`

- **Major, fixed.** Segment and token parsing reserve space for terminators. Internal command expansion keeps its output in scope and expands only the parsed token length. Command building rejects overflow, while multiple-file markers can continue on a new command. Requester defaults and title assembly respect the destination capacities.
- **Major, fixed.** Requesters initialize their file fields, consume ASL results before freeing them, and reject cancelled destination selection. Each invocation creates a private directory for its script and captured output. Script writes and the final close are checked before launch. Synchronous output commands publish their completion port and skip the wait if launch fails.
- **Runtime limit.** An asynchronous output command can take ownership of its script after the launching command returns. For asynchronous commands without an output window, DOpusRT waits for the command and removes its script and empty workspace. An asynchronous capture publishes its output path in the lister status and remains available. Configured asynchronous output windows and interrupted output-window waits retain their scripts until there is an ownership-return protocol. The existing `DOpusRT -p` protocol relies on the output script reaching its completion command.
- **Runtime checks.** Expand multi-command functions, both requester types and stored arguments. Check launch failure, output redirection, Ctrl+C while waiting, and overlapping invocations.

## Verification

The 12 reviewed translation units cross-compiled against the local PowerPC AmigaOS SDK. Host checks extracted from the implementation ran with undefined-behavior checks and verified exact buffer ends, whole-word matches across file reads, hex and escaped input, independent search results, malformed markers, and command token capacities. The file, screen, and task lifecycle checks listed above require an AmigaOS runtime.
