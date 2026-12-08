# Directory Opus 4 OS4 service review

The review covers twelve C translation units in `program-os4/src`. It follows their normal entry points and checks path, memory, process and message ownership against callers. Source references identify functions in the baseline. The twelve files passed an AmigaOS 4 cross-compiler syntax check before changes, with existing warnings in `recurse.c`, `select.c` and `tasks.c`. OS4 runtime scenarios below require the target environment.

## `archive.c`

The archive service presents XAD entries in the active lister, extracts selected entries to temporary files, and extracts entire archives into a destination. `getdir()` and the recursive operation in `main18.c` use `readarchive()` and expect the archive info to remain live for later extraction.

- **Major — `readarchive()` ownership and matching.** The disk-archive fallback installs `xai2` in `dir->xai` and immediately frees it. The entry-prefix loop keeps reading after both strings end together, and can emit an empty entry. Transfer ownership only on success and compare the directory prefix without crossing the end of either string. Skip empty relative names.
- **Major — `extractarchive()` destination and completion.** The extraction passes archive member paths directly to XAD after a fixed-size concatenation. Validate that output names are relative AmigaDOS child paths, reject ambiguous or truncated joins, and treat actual extraction failures and cancellation as unsuccessful. Directory flags are a bitmask. `main22.c` relies on the extraction result to report success. The XAD overwrite callback must also have a valid abort result.
- **Major — `unarcfiledir()` path construction.** The archived directory is found by searching for the archive basename anywhere in the lister path. An ancestor can share that name, and unconditionally advancing past the end of an exact match reads beyond the string. Use the actual archive-path prefix, check joined paths, and preserve the generated temporary filename contract used by selection and recursive functions.

Verification should cover an exact directory match, disk fallback lifetime, nested archive browsing and temporary extraction, extraction cancellation, and destination validation for unsupported member names and paths.

## `buffers.c`

The two listers maintain circular directory-history lists. This file finds, clones, relabels and refreshes buffers, and sends user-entry events over ARexx. `main22.c` calls `renamebuffers()` with directory prefixes including their separators, and `select.c` passes the intended destination pane to `bringinbuffer()`.

- **Major — `replacepart()`.** The copy size excludes the terminator, so the final byte of the old suffix is lost whenever a directory above a buffered path is renamed. Construct the new path using the suffix and its terminator. Leave the old path intact when the result cannot fit.
- **Major — `findbuffer()` and `bringinbuffer()`.** Lock match state can carry into a different buffer after a date mismatch, and importing from the other pane uses the active pane in place of `win`. Scope the comparison to each candidate and honor the explicit pane argument.
- **Major — `copydirwin()`.** The copy overwrites archive flags without transferring or loading the XAD resources and calls `freedir()` in a mode that retains previous destination archive state. An archive copy should reopen its source path for independent ownership. Copying regular entries should release any old archive before filling the target. Treat a self-copy as a no-op.
- **Major — `userentrymessage()`.** Requests share `general_port` with other task replies. Cancellation leaves an outstanding message and later waits accept any reply on the port. A dedicated reply port and explicit pending-reply ownership are needed to allow cancellation safely. Also release `Forbid()` before showing the missing-handler requester.

Verification should cover descendant rename, stale and matching locks across several buffers, cross-pane import, archive-to-regular and regular-to-archive copies, and handler reply or cancellation while a task call is pending.

## `complete.c`

`do_path_completion()` takes the current pathname gadget text, builds a sorted match list using `ExamineDir()`, and cycles through matches using Tab or Shift+Tab. The completion record and native directory buffer each store a 256-byte path.

- **Major — local path and result size.** The local `path[256]` receives a copy with `PATHBUF_SIZE` (1024) as the destination bound. Later, the function updates the gadget before an unchecked `AddPart()` using a 256-byte limit. Check the source against the local capacity, build the selected pathname within that same capacity, and update the gadget only after joining successfully.

Verification should cover completion at the 256-byte path boundary, an overlength candidate, empty prefix, a single candidate and wraparound in both directions.

## `dirtree.c`

`dotree()` reads the recursive directory structure produced by `recursedir(R_GETNAMES)` and adds custom rows with a display string and a usable pathname. `select.c` uses the pathname to navigate when the user activates a tree row.

- **Major — `dotree()` and `build_tree()`.** Allocating only the display buffer is sufficient to enter the builder, which then dereferences a potentially absent parent array and can create rows without paths. Static recursion depth remains incremented on an early child failure. Unbounded indent writes and unchecked DOS joins can corrupt the render buffer or publish invalid row paths. Require all working storage, make the depth local to a build, check the render and path capacities, and preserve recursion and allocation failure results.

Verification should cover nested siblings, canceled scans, allocation failure followed by another tree request, and the pathname and display depth limits.

## `dopusfunctions.c`

The translation unit defines the internal command names and aliases, ARexx argument and result state, the ordered Modify attribute names, and shared search state. `rexx_dispatch()` consumes the command table until its null sentinel. The Modify dispatch in `main17.c` relies on the order of its attribute names.

The command and attribute arrays use separate sentinel conventions and match the readers. The command aliases intentionally share function numbers. No source change identified here. Cross-compiler syntax verification passed.

## `iffload.c`

`LoadPic()` obtains the screen, loads a picture datatype, and puts its bitmap in a Reaction window. `WaitForMouseClick()` is shared with the font preview in `main16.c`. The show path in `main15.c` distinguishes escape and the unavailable-picture result.

- **Major — `LoadPic()` failure states.** The code dereferences the screen and bitmap header without checking that the screen lock and datatype attributes succeeded. A Reaction object survives an `RA_OpenWindow()` failure. Validate acquired objects before use, dispose the window object whenever allocated, and preserve the viewer's return-code contract.

Verification should cover missing datatype attributes, a failed window open, a successful display, and click and keyboard dismissal through both entry points.

## `launchexternal.c`

The shared launcher starts ConfigOpus and DOpus_Print with a Workbench startup message. The parent owns the argument array, startup message, segment and reply port while the child can use them. The file also implements standalone icon information display and module preloading.

- **Major — `start_external()` and `close_external()`.** Taking the address of `pr_MsgPort` from an unchecked process result hides process-creation failure. The early-failure cleanup reads an uninitialized startup return code. The segment flag test negates the entire flag word before masking. Initialize the result before fallible setup, check the process first, and test the save bit directly.
- **Major — `doconfig()` child lifetime.** The child can reply and exit before it publishes its command port. The parent then waits through the polling limit and can release stack arguments, startup message and executable resources while a late child still owns them. Detect a startup reply during the handshake and wait for ownership to return when abandoning a launched module. After a successful configuration, reconcile cached segments with the new flags before replacing them to avoid leaking preloaded handles.
- **Major — `dopus_print()` viewer request.** The print message copies a full path into `file_data[PATHBUF_SIZE]` via a hard-coded 256-byte bound. The viewer can open a longer path. Use the shared buffer capacity, consistent with the normal ARexx print-port handler.

Verification should cover process creation failure for loaded and uncached segments, early or late ConfigOpus startup, changed preload settings and print paths beyond 255 bytes.

## `recurse.c`

The file provides recursive deletion, byte/block counting and a filename hunt over AmigaDOS examine contexts. `main22.c` uses a return of zero from deletion to attempt to delete the root and a return of `-10` to terminate traversal. `myabort()` clears `status_haveaborted`, so callers must use the return value to propagate a child abort.

- **Major — `recursive_delete()` path and return ownership.** Every attempt allocates a path without checking or freeing it, directory recursion ignores its return, and unprotect uses a relative name while the normal delete uses a joined path. The automatic unprotect branch adds bytes even if its second delete fails. Construct the full path once per entry, ensure it is freed on every exit, use it for all filesystem operations, propagate child abort, and count only successful deletes.
- **Major — `recursive_delete()` error and link handling.** A failed context can be released and reported as success. The function can also traverse hard directory links because `EXD_IS_DIRECTORY()` includes them. Align destructive traversal with the older walker, which distinguishes links and skips following them. Preserve an explicit failure or abort instead of overwriting it based on `IoErr()` after leaving the loop.
- **Major — `recursive_getbytes()` error and block arithmetic.** Failed context creation and failed enumeration can produce a cached partial result. The narrowing intermediate and unsigned accumulation can misstate the size of large directories. Preserve the caller's stop result on incomplete reads and use checked block arithmetic consistent with the 32-bit fit counter and 64-bit byte total.

Verification should cover failed context and allocation, protected entries, a child abort, filtered skips, directory links, a large directory and a nested read failure.

## `rexx.c`

The application port handles both ARexx commands and print-module IPC. An unrecognized internal command is forwarded to the external `REXX` port. An asynchronous reply retains the original request until the forwarding reply can be relayed.

- **Major — `rexx_dispatch()` forwarding ownership.** The routine suppresses the reply even when forwarding fails to create or send a request. In that case the original script waits indefinitely. Suppress the reply only after successfully handing off the request and otherwise return the existing no-command result. Also handle a missing command argument before whitespace scanning.
- **Major — ARexx reply teardown.** An outgoing Rexx command's result contract uses result two either as an allocated result string or as a secondary error code. Release an allocated result once handled and request `RXFF_RESULT` when forwarding for a caller who wants a result. During dispatch, avoid replying twice if shutdown already finalized the active request. The signed 32-bit conversion buffer should include room for the sign and terminator.

Verification should cover forwarding without a REXX host, a successful forwarded result and error, a full pending queue, a minimum 32-bit result and shutdown during dispatch.

## `select.c`

The file handles click, drag, double-click and pattern selection. It updates selection totals, controls the linked `.info` selection option and activates files or directory rows. `main17.c` maps ARexx selection arguments to the same selection routine and restricts recognized criteria.

- **Major — `dopus_select()` and drag continuation.** Unlike `defselect()`, `dopus_select()` omits a lower-bound row guard before traversing the linked list. The autoscroll loop treats `total - visible_lines` as a reachable offset even when it is negative. Check the row and clamp the maximum offset so users can exit a drag in short listings.
- **Major — `wildselect()` and `doselect()`.** Case-insensitive pattern matching first copies the candidate via an unbounded uppercase routine into a 256-byte buffer. Custom buffer-list and tree comments can carry longer strings. Match the original case directly, preserve empty-comment matching, and use only successfully parsed wildcard patterns.
- **Major — `doactive()`.** The file double-click path switches `data_active_window` to the source before lookup. A failed cross-pane action leaves that switch in place and the caller proceeds as if the destination had been activated. Build the lookup path from the source pane and switch back on the failed-action path.

Verification should cover negative and visible rows, drag beyond a short listing, selection of entries with long custom text, invalid patterns, empty comments, and cross-pane activation with and without a matching action.

## `tasks.c`

The hotkey task manages a Commodities broker and message ports. The clock task owns a `timer.device` request and exposes a command port used by `select.c` and shutdown. Main-task senders already treat a null task port as unavailable.

- **Major — task startup resources.** The hotkey task dereferences a failed port allocation. The clock task can both dereference failed port allocations and send a request when `OpenDevice()` fails. Initialize the request, make task-owned resources usable before publishing command ports, and release partial resources and clear the public handle on exit.
- **Major — `clocktask()` request lifecycle.** It submits the same IO request again after the completion signal without a `WaitIO()` to consume the previous completion. On device completion, finish the previous request before sending it again, and keep the existing abort/drain path for quit.

Verification should cover startup failures, multiple timer ticks, pause/resume during drag and task shutdown with an active request.

## `view.c`

The viewer launches a separate process and optionally waits for a death message. The process opens its display, loads a file, displays or prints text, ANSI or hex, and handles navigation and search. `main20.c` uses the viewer port and running count to close asynchronous viewers. `assembly.c` line counters assume a nonempty buffer, and several navigation positions are signed 32-bit in `inc/view.h`.

- **Major — `viewfile()` launch ownership and process cleanup.** A failed search-string allocation is dereferenced. A synchronous viewer can be launched without a death-message object and then read freed arguments. Async launch failure leaks those arguments. In the child, display setup failure bypasses `vdata` cleanup, and async count decrement occurs even when the count was never incremented. Allocate all required startup resources before launching, release each according to process ownership, and balance asynchronous accounting on every exit.
- **Major — `view_loadfile()`, `view_displayall()`, `view_makeuphex()` and `view_printtext()`.** A 64-bit examined size is narrowed for allocation before full-size reads, and an open failure frees a pointer the caller later frees. Empty and short reads lead to invalid text or hex accesses. Bound file sizes by the existing signed offset model, keep one cleanup owner, track actual bytes read, bound text scans before dereferencing, and format hex rows from available bytes only. Advance printing by a validated row offset.
- **Major — `view_print()`.** Text tab expansion extends the input loop length as well as output and writes to a fixed-size line buffer. Track input and output lengths independently and bound each emitted character or tab space to the rendering buffer. Use a valid per-view tab width.
- **Major — `view_idcmp()`.** The wheel event reads Intuition message-owned fields after replying. Copy the wheel delta before `GT_ReplyIMsg()`. The percentage gadget compares against the number label's ID and uses overflowing arithmetic, bypassing percentage conversion. Apply the conversion to the interactive gadget and clamp before computing the target line.
- **Major — `view_setupdisplay()` and status gadgets.** Viewer tasks share mutable gadget pointers, labels, tags, window attributes and status storage. Closing one viewer can leave another using freed gadgets. Keep mutable display state per viewer, check screen and gadget acquisition, and clean up based on resources acquired by that viewer.

Verification should cover synchronous and asynchronous launch failure, multiple viewers and close, empty and very large files, short hex rows, EOF with and without newline, tabs and wide windows, wheel and percentage navigation, and short final-page printing.
