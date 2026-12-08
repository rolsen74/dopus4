# Core OS4 source review

This review covers the application bootstrap, lister implementation, file operations, audio, iconification and event dispatch. Each file was assessed for its role, failure paths, caller contracts and verification needs. Source locations below refer to the audit baseline. The findings were established by source and contract inspection. AmigaOS runtime behavior remains to be verified.

## `main.c`

The entry point acquires OS interfaces, opens startup paths, allocates shared state and transfers control to the Intuition event loop. `SetUp` constructs the screen and lister layout. Later helpers manage fonts, drag bitmaps and configuration data.

- **Major, lines 193–225.** Workbench startup accepts the path buffer even when `NameFromLock` fails. Startup also dereferences the NIL file handle before checking `Open`, and the memory-pool condition only rejects failure of all five required pools together. Preserve the previous valid Workbench path on lookup failure and use the existing partial-startup cleanup on failed resource acquisition. `astring` and the directory/help/filetype/menu loaders use independent pools.
- **Major, lines 1381–1418.** Drag setup uses the screen depth to populate the fixed-size `BitMap.Planes` array. Use drag only up to the number of representable planes until display-safe drag rendering is available. The selection code in `select.c` already leaves drag disabled when the buffers are absent.
- **Major, lines 1457–1513.** Configuration reload opens a new locale on every call and retains only the latest handle. Its language copy relies on a dot delimiter and ignores the string terminator and destination size. The fallback help-file lookup also returns success after an unsuccessful search, skipping the guide branch. Reuse the locale until shutdown, bound the language copy, and return the actual fallback result. `main15.c` and `main17.c` call this code after startup. `main20.c` closes the retained locale.
- **Major, lines 1311–1341.** A resident font handle that fails the size or proportional-font test is overwritten as the fallback searches proceed. Close that handle before retrying and keep each diskfont call conditional on its interface. `SetUp` owns the handles returned successfully.

Verify startup with each acquisition failing individually, session reload with unchanged and long locale names, help and guide fallback ordering, custom display depth, and font substitute behavior.

## `main2.c`

`getdir` clears the lister and enumerates its directory or archive. The rest of the file manages scroll positions, display strings and lister drawing.

- **Major, lines 192–299.** Failed context creation or a directory read error still reaches the final success return. Allocation failure sets `tot = 0`, but that is also discarded at return. A partial buffer can subsequently appear complete. Record the enumeration error before other DOS operations can change `IoErr`, preserve the existing aborted return state, and mark partial scans so `buffers.c` can treat them as incomplete. Both startup and `startgetdir` currently discard the return, so changing only the return value misses the normal lister path.
- **Major, lines 142–148.** With expanded paths enabled, failure of `NameFromLock` still overwrites the active path and lister directory using its scratch buffer. Commit the expanded path after successful conversion.

Verify empty directories, interrupted/failed enumeration, archive fallback, and preserved spelling after a failed expansion. Compare `DWF_ABORTED` handling in the buffer cache and refresh paths.

## `main3.c`

The file manages parent/root navigation, directory-entry allocation, ordering and linked-list bookkeeping. It also launches selected tools and coordinates busy state.

- **Major, lines 80–92.** Archive root navigation retries an unsuccessful lock while it can shorten the path. When `FilePart` stops advancing, the loop keeps retrying the same name. End the search at that point and report failure. The root command and parent fallback already consume a boolean result.
- **Major, lines 369–403.** Buffer-list insertion compares a raw incoming comment with a stored comment that is optional after allocation failure. Its sort path already checks missing comments. Use the same safe ordering policy across insertion and sorting.
- **Major, lines 635–682.** Numeric filename comparisons convert the whole prefix to a signed integer, where legitimate long prefixes exceed its range. The hex suffix scanner also skips only decimal digits. Compare digit spans without converting to fixed-width integers and preserve the existing leading-zero preference. `entryorder` is shared by insertion and resorting, so both flows inherit any comparator change.

Verify unavailable archives, empty comments during buffer-list creation, and decimal and hexadecimal sort order for short, long, equal and reverse-sorted names.

## `main4.c`

This file owns directory creation, icon copying and creation, ARexx path conversion, file loading and small screen helpers.

- **Major, lines 165–267.** Icon path normalization removes the first matching substring instead of an icon suffix. Icon operations can target a different object when a parent or filename contains that substring. The source existence probe and both icon calls need the same case-insensitive terminal-suffix rule. When reading the source icon fails, `copyicon` leaves its error out-parameter unset before `iconwrite` presents it. The default-project icon path must also restore `do_DefaultTool` when its original pointer was null before freeing the icon.
- **Major, lines 343–362.** `readfile` claims the full file size after an unchecked read. Its size discovery relies on the older `CheckExist` contract with a 32-bit size. Use the size of the opened file, reject sizes outside the allocation/read contract and release the allocation on an incomplete read. `main16.c` and `main7.c` consume the advertised size and distinguish I/O failure from allocation failure.
- **Major, lines 62–108.** Directory creation ignores truncation when copying the base directory and failure when appending the requested name. Check both before using the path in `CreateDir`. Check the optional icon suffix separately so a directory already created remains a successful directory operation at its original path.

Verify short/empty file reads and error ownership, icon names and parent paths containing `.info`, missing custom icons, and directory paths too long for the current buffers.

## `main5.c`

This file contains the shared file-transfer loop, delete handling, wildcard rename and cached-buffer timestamp updates. Copy and move operations in `main22.c` consume its results, and recursive transfers in `main18.c` reuse the copier.

- **Major, lines 76–204.** `copyfile` subtracts the requested read length before validating the result, accepts partial writes and ignores destination close errors. Its empty-file branch accepts a failed close and bypasses cached metadata initialization. Validate I/O and close results, route empty and nonempty files through common metadata handling, and use the existing error/abort contract. The move path can delete the source when this function returns success, so false success risks data loss. Existing destination replacement also opens the final path before completion. Retaining an old destination on failure requires a staged overwrite and coordination with the replacement branches in `main22.c`.
- **Major, lines 393–482.** Wildcard matching can continue after the name terminator and destination construction has no capacity contract. Require a complete source match, stop at the input terminator, bound generated output and return failure on overflow. Coordinate the prototype and two `main22.c` calls, where the generated filename updates the final rename path.

Verify read/short-read/write/short-write/close failures, cancellation, all metadata options, zero-byte files, and wildcard non-matches, multiple captures and output bounds.

## `main6.c`

This file prepares printable lister data, manages DOS notifications and supplies gadget, mouse and lister helpers.

- **Major, lines 83–120.** A failed `StartNotify` clears the name but keeps the allocated request. `endnotify` treats the cleared name as inactive and skips freeing the object, so retries allocate repeatedly. Free the failed request at the point of failure and clear the stored pointer when ending a successful notification.
- **Major, lines 190–205.** Gadget hit testing divides by the computed cell dimensions before verifying that the gadget bank is present and that the dimensions are usable. The OS drop dispatcher in `doidcmp.c` can enter the helper whenever a bank exists. Reject absent rows or nonpositive dimensions before the calculation.

Verify repeated StartNotify failure then success, lister change and shutdown cleanup, and drop locations with the gadget bank hidden.

## `main7.c`

The sound code plays datatype audio, reads and decodes legacy 8SVX samples, and implements the audible bell. `main22.c` calls `kill8svx` immediately after the legacy player returns.

- **Major, lines 107–154 and 467–509.** A failed AHI open can leave its interface, device, request or port absent. Callers immediately invoke `CloseAHI`, which always calls through the interface and closes before dropping the interface. Release each acquired resource conditionally, in reverse order. Stop callbacks before releasing the signal slot and clear owned handles as they are released.
- **Major, lines 193–260.** The legacy decoder uses declared FORM/chunk sizes and payload fields before establishing that the file buffer contains them. The raw path also reads the IFF length even for a short raw sample. Validate the FORM extent, chunk headers, payload sizes, padding and decompression size before use. Return the existing IFF-format error where the file identifies itself as 8SVX and cannot be decoded. Preserve raw audio for other file types.
- **Major, lines 60–81.** Datatype playback returns success when signal allocation fails, and releases a signal before disposing the audio object. Release the object before returning the completion signal to the system.

Verify missing AHI and partial acquisition, ordinary raw and IFF playback, rejected IFF structure, stop/loop behavior and repeated sound use.

## `main8.c`

This file checks executable signatures, opens a shell, applies destination replacement policy and builds lister/requester gadgets.

- **Major, lines 33–42.** `checkexec` compares a four-byte signature even after a short or failed read. Require the complete signature before classification. File launch and icon decisions call this helper.
- **Major, lines 164–170.** The directory replacement prompt uses the source length returned by `Strlcpy` as an offset into the destination, then passes an unrelated fixed capacity to the second formatter. Use the actual written length and the remaining capacity, or format the prefix and message independently before bounded concatenation.

Verify small and unreadable files, known executable signatures, and a directory replacement prompt with a long localized prefix.

## `main9.c`

`bytes` reports disk capacity and free space, including a RAM-specific estimate. The remaining helpers reserve and release palette pens and set drawing modes.

- **Major, lines 33–68.** Capacity calculation reads `InfoData` when either the allocation or `Info` fails. The RAM-specific branch also assumes a nonzero block size. Check the allocation, query and divisor before arithmetic and return the existing unavailable-size result with initialized outputs. `seename` in `main13.c` supplies both of the out-parameters and the display uses the result.
- Palette lifecycle was checked against main-window setup/shutdown and iconified button-strip cleanup. Those call sites release pens before closing their window.

Verify regular and RAM volume totals, failed Info, zero block size and DOS object ownership.

## `main10.c`

This file provides date parsing, ARexx dispatch, directory and device commands, screen layout helpers, and unique port creation.

- **Major, lines 265–283 and 436–462.** Screen fallback can use an unwritten `Screen` snapshot. The library's `GetWBScreen` helper leaves its output unchanged if it cannot lock the public screen, and `clone_screen` does not check `GetScreenData` before using its bitmap. Preserve requester geometry and choose a safe fallback mode when no screen snapshot is available. Coordinate the same contract with `SetUp` and iconification, which also read the snapshot.
- **Major, lines 465–486.** Port creation tests the names after writing them with `snprintf`, but ignores truncation. Multiple consecutive candidate names can collapse to the same buffer contents and keep the global `Forbid` held. Reject truncated candidates, release `Forbid`, and report a failed port allocation to the only caller in `main.c`.

Verify requester placement on a normal public screen or Workbench, unavailable-screen behavior, and bounded name generation after collisions.

## `main11.c`

Iconification switches between Workbench integration, a compact status window and a button strip. Its loop combines Workbench, hotkey, timer, Intuition and ARexx events.

- **Major, lines 116–131 and 364–375.** Iconified startup assumes that both the Workbench snapshot and draw info exist. For the clock, it starts I/O after a timer-open attempt regardless of the result. Use safe screen/draw-info defaults and start the clock only after opening the device successfully. Free the port on a failed open and tie clock teardown to successful initialization.
- **Major, lines 403–410 and 518.** The Docky loop assumes a non-null `applibport` after application registration. `main.c` does not guarantee a port when attribute retrieval fails. Guard the port used in the wait mask and message dispatcher.

Verify iconify/uniconify in each UI mode, failed default-screen and draw-info lookup, unavailable timer and Docky registration without a message port.

## `doidcmp.c`

The foreground dispatcher handles hotkeys, ARexx, Workbench drop messages, directory notifications, keyboard input, menu actions and mouse gestures.

- **Major, lines 248–262 and 889–967.** The MouseWheel path reads the Intuition message and event payload after replying to the message. Read the wheel delta while the message is owned, then process that scalar after the reply.
- **Major, lines 48–51 and 94–98.** The wait mask tests the Docky preference but dereferences `applibport` even when registration failed. Guard actual port availability before including its signal or draining it. Use the same predicate as the iconified event loop.
- **Major, lines 158–201.** Workbench drop handling dispatches copy and configured filetype/gadget actions after unchecked path assembly. Build and validate the absolute path before directing the operation or changing a lister buffer. Keep the existing message-reply contract on failed items.

Verify normal wheel directions, no wheel payload, failed Docky registration, and Workbench drops with valid and unavailable lock names.

## Verification notes

Existing entry points and cleanup were used to establish the call contracts. The local PowerPC AmigaOS compiler is available. A cross-build can check source and interface compatibility, and AmigaOS execution is needed to verify Intuition, Workbench and device interactions.
