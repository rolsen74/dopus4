# Program operations review

This review covers each source file from `main12.c` through `main22.c` and `custom.c` under `program-os4/src`. The findings cite the source before remediation. The review traces UI commands, ARexx, the file-operation dispatcher, and the AmigaOS resource contracts into the affected implementations. The local PowerPC AmigaOS compiler and SDK are available for compilation. Behavioral checks below describe the expected results.

## `main12.c`

`dodiskinfo` finds a device from a path and opens Workbench disk information on the main or public screen. `getsizestring` formats the lister's free space and `doAllocVec` supplies cleared shared allocations used throughout the program.

- **Major, lines 49–64.** The original DOS lock is released only when device-name resolution succeeds. A failed public-screen acquisition can also reach the unlock call. Release every acquired path lock and release only a successfully acquired public screen.
- **Caller and verification.** The DiskInfo dispatch in `main17.c` provides either a formula-free path argument or the active lister path. Trace success and failure of the initial lock, device-name query, device lock, and public screen acquisition. `getsizestring` is used by `displayname` and its display conventions have existing callers.

## `main13.c`

Formats dates, renders volume names and free-space status, relabels disks, and resolves a volume from a filesystem lock.

- **Major, lines 78–82 and 189–202.** The archive name loop checks the pointer rather than its terminator. The free-space label stores text before its output buffer when the fitted count is shorter than the complete number, and attempts to shorten an already empty volume label indefinitely while `dotextlength` has a special zero-length contract. Use the actual source terminator and a fit-aware right-aligned suffix with bounded text and initialized lengths. Recompute the suffix text on every draw.
- **Major, lines 260–282 and 300–325.** Relabel indexes the final character even when the new label is empty. Volume lookup assumes DOS info allocation and the subsequent query both succeed. Validate those results and release the lock on each acquired path. DOS uses zero for this routine's failure result.
- **Major, lines 340–349.** The date conversion copies a partially initialized stamp even when DOS rejects the input. Make the validity result explicit to the DateStamp operation and selection parser or use an initialized, documented fallback.
- **Caller and verification.** Check `main2.c` and `buffers.c` volume-name buffers and their zero/nonzero handling. Check narrow, empty, long and archived lister labels, empty relabel input, failed volume queries, and accepted/invalid dates.

## `main14.c`

Implements assigns, path expansion and wrappers that resolve the primary target of a DOS multi-assign before checking existence or metadata.

- **Major, lines 176–219.** The existence wrapper advertises a 1024-byte capacity for a 255-byte buffer. The assignment resolver increments a possibly absent colon pointer and returns success after an unchecked path append. Resolve only explicitly qualified names, use actual output capacities, and return success only for a complete resolved path. The wrappers retain their original lookup fallback on resolution failure.
- **Major, lines 55–65 and 223–240.** Path expansion ignores the name-query result, leaving assign editing able to proceed with a failed expansion. A blank edit has deletion semantics in this requester. Keep the existing assignment displayed when expansion fails and make expansion return the name-query result. Use the exact requester capacity, based on the library requester's max-length contract.
- **Caller and verification.** Cross-checked `PATHBUF_SIZE` and `FILEBUF_SIZE` in the shared library header, and `main18.c`, `main22.c` and custom requester callers. Verify qualified assigns, relative paths, name-query failure, truncated append, and explicit assign removal.

## `main15.c`

Routes double-clicks through recognition, archive browsing, font, executable, picture, audio, icon information and default actions. Dispatches built-in Opus commands and search-result interactions.

- **Major, lines 132–162.** Archive probing sends an unchecked allocation into DOS Read and recognizes the configured probe length regardless of the actual read result. The subsequent archive-name comparison uses the address of an unrelated output buffer. Check the allocation and read; pass the actual available byte count, and use the original path base when splitting the archive name.
- **Major, lines 225–255 and 625–750.** Icon information truncates the full path before stripping the extension and then passes a pathname along with the already locked parent. Build the icon's base name from the selected entry for the parent-relative Workbench call. Standalone commands represent a detached source with index -1, yet Relabel and Delete index the lister arrays directly. Guard the lister tests and preserve detached operation handling.
- **Major, lines 296–333.** `filesearch` stores a 64-bit search position in an `int`, making matches beyond the signed range look unsuccessful. Keep the 64-bit result through its success comparison.
- **Caller and verification.** Cross-check `main4.c:getarexxpath` and `main22.c:dofilefunction` for detached source and destination behavior. Check allocation failure, short probe reads, archive paths with a drawer component, Workbench icon info on long drawer paths and search on large files.

## `main16.c`

Recognizes bitmap-font sizes, renders previews, loads legacy help records, opens AmigaGuide topics, and updates lister size totals.

- **Major, lines 34–61 and 65–195.** Font recognition writes before the path when no separator precedes its final part. It accepts an empty numeric part. Font preview uses the requested size as its row step and a one-byte character counter to detect the end of the range. Require a real size component, use a positive actual font height and an integer glyph counter, and guard cleanup when running without the main window.
- **Major, lines 210–283 and 405–487.** Help records are linked before their message is allocated, and help reload drops the global list without freeing the previous entries. Bound the AmigaGuide node copy by the supplied size and avoid dereferencing an absent main window.
- **Caller and verification.** `main15.c` calls font recognition or previews from iconified paths, and `main17.c` can reload help. `main20.c:freehelp` owns the matching per-record release. Check high glyph values, absent main Window, truncated help records, reload and long command names.

## `main17.c`

Parses ARexx arguments, exposes lister/status/configuration operations, and dispatches commands shared with custom functions.

- **Major, lines 515–519, 961–978, and 1461–1470.** Select-pattern status uses an unchecked lister index, user-entry placement dereferences a null search result, and display length iterates six slots over a five-element map. Follow the adjacent status fallback for invalid lister indices, reject invalid insertion positions, and iterate the map's actual length.
- **Major, lines 214–231, 581–626 and 1616–1625.** The configuration-load reply reuses an unrelated parser counter for success. Buffer switching starts from the current buffer, so it selects an index relative to the displayed position. Setting a positive offset on a short list may make it negative. Window box changes consume four values with room for one fewer. Use explicit success, index from the first buffer, clamp offset in both directions, and require four coordinates after the option name.
- **Major, lines 655–689, 1305–1320.** The first-node setter accepts native process addresses under its existing scripting contract. That compatibility-sensitive interface requires a policy decision beyond range fixes. List-format amendments should validate display IDs against the shared display constants before list consumers use them.
- **Caller and verification.** Cross-check `rexx.c` and `custom.c:handlefunctionss` for argument buffers and dispatch. Check both panes, first/last and invalid insertion positions, switching to a buffer before the active buffer, short lists, complete modern window arguments, and five supported display-length fields.

## `main18.c`

Uses an explicit traversal stack for recursive copy, delete, search, metadata updates, directory-tree data, and custom-function path expansion. It enumerates DOS locks or a temporary archive lister.

- **Major, lines 59–149 and 427–460.** The FIB allocations and Examine calls are unchecked. A subsequent allocation failure leaks the root lock, and a failed stack allocation can revisit the same archive entry instead of unwinding. Centralize cleanup for all acquired locks and propagate enumeration/setup failures.
- **Major, lines 501–519 and 667–679.** An archive extraction failure continues the main loop without advancing the current entry. Route both branches through the existing iterator advancement or return an operation error, and release a successfully extracted temporary file before aborting a replacement prompt.
- **Major, lines 285–305, 516–600 and 685–731.** Recursive copy may return zero after an explicit skip, failed extraction, or failed child copy, which permits the caller to remove a replacement backup. A delete increments its total even when the delete helper reports skip or failure. Preserve failure across later successful entries, count only successful deletes, and reserve complete-copy success for transactions that may discard the old directory.
- **Caller and verification.** `main22.c` uses zero as complete success when replacing or moving a directory. `main5.c:delfile` returns positive on success, zero on skip/failure and negative control results. Cross-check archive traversal against `archive.c:arcfillfib`. Check allocation and nested lock failures, archive iteration after failed extraction, partial replacement, and abort after copying entries.

## `main19.c`

Saves and restores lister selection, wraps requesters, interprets filetype recognition instructions, and searches file or viewer buffers.

- **Major, lines 48–61.** Reselection allocates from aggregate counters but fills from actual selected entries. A disagreement can overrun the snapshot. Count actual selected entries before allocation and copy exactly that many records.
- **Major, lines 508–567 and 597–677.** Decimal move instructions parse into one variable and seek with another, while relative move consults stale error state. Plain match compares the original input length after reading at most 256 bytes. Validate offsets and pattern size before reads, preserve valid negative relative moves and unsigned hexadecimal bytes, and reject malformed partial encodings.
- **Major, lines 682–820.** Search compilation can exceed the match buffer and empty searches enter comparison with an uninitialized pattern. Whole-word mode reads one byte past the supplied logical range, and file-chunk overlap lacks a defined boundary byte. Bound compiled length, reject empty patterns, and carry the needed boundary context across file windows.
- **Caller and verification.** Cross-check `main15.c:filesearch`, `view.c` and recognition definitions for match result conventions. Check multi-byte patterns, chunk boundaries, input decoding and exact end-of-buffer matches, and preservation of the top visible entry in reselection.

## `main20.c`

Shuts down task workers, view processes, runtime display and resources. Provides task messaging and help cleanup.

- **Major, lines 185–189.** Help reload abandons each old list in the long-lived pool. Traverse the list and free strings and records by their original allocation sizes in coordination with `main16.c` record publication.
- **Major, lines 239–246 and 256–284.** The viewer's published message port can disappear between lookup and use. Task messages wait on a shared reply port, discard unrelated replies, and spin if the matching reply has not arrived. Keep the port lookup and signal in one protected section, and allocate a private reply port for each synchronous worker request.
- **Caller and verification.** `buffers.c` also consumes replies from the general port, and worker message handling replies to its supplied port. Check normal and failed task-message allocation and ensure concurrent unrelated messages keep their recipient and ordering.

## `main21.c`

Lays out drive and command gadgets, computes text extents, positions paging controls, and builds menu text and dividers.

- **Major, lines 62–85, 128–157, and 453–455.** Drive paging only knows it returned to the starting offset when that offset is step-aligned; the slider can leave an unaligned start and all remaining slots can be empty. Gadget border copying assumes border creation succeeded independently of later allocation, and menu background padding computes an unbounded byte count into an 80-byte row. Stop drive search after one wrapped scan, copy only valid pairs of borders, and clamp menu padding after guarding zero-width space glyphs.
- **Major, lines 237–243 and 655–670.** Underline stripping writes until the end of an arbitrarily long configured name into a 256-byte local buffer. Pass the destination capacity and clear the underline offset if the corresponding character is clipped.
- **Caller and verification.** Drive paging also originates from ARexx. `dotextlength` is used by disk status, listers and gadget labels. Check all-empty drive pages, slider starts between full pages, failed allocations, and wide menus and gadget labels.

## `main22.c`

Coordinates interactive and ARexx file operations, recursive traversal, progress, lister updates, and source/destination metadata.

- **Major, lines 43–68 and 107–190.** Destination lookup can be valid without an attached lister, but the archive restriction dereferences the lister for any destination path. The operation pool is allocated before early returns and checked only indirectly. Recursion prevention uses raw path prefixes, rejecting similarly named siblings, and releases the source lock twice when destination canonicalization fails. Compare directory lock ancestry and release each acquired lock once. Allocate the pool after entry selection and free it on buffer-allocation failure.
- **Major, lines 1263–1290.** Cross-volume directory replacement moves entries incrementally, then removes the new destination tree on error to restore the previous destination. This loses source entries already removed before the error. Copy the replacement while retaining its source, keep the backup through a complete copy, and perform source deletion only after commit. If source cleanup fails, retain the committed destination with the copied files.
- **Major, lines 508–525, 716–747, 1344–1361 and 2532–2566.** CheckFit can compute with an invalid block size or dereference a failed DOS info allocation. It also narrows arithmetic before multiplying by block size. Directory move updates the destination entry using the source pane and can pass an invalid `addfile` result to `setdirsize`. Update the correct pane only for allocated entries and use 64-bit accounting.
- **Major, lines 2166–2198.** Encrypt removes an existing destination before copying and treats the copy helper's negative abort return as success. Reuse the copy helper's staged replacement and interpret its return codes consistently with Copy.
- **Caller and verification.** `main15.c` passes pane index -1 for detached paths. `main18.c` and `main5.c` provide traversal and lower-level copy or delete results. Check source deletion failure, partial recursive copy, destination aliases and sibling names, detached paths, large CheckFit totals, and interrupted Encrypt replacement.

## `custom.c`

Runs configured multi-command functions, expands internal argument markers, produces temporary command scripts, launches ARexx or DOS execution, and reloads file metadata.

- **Major, lines 111–151, 196–205, 474–479 and 1074–1097.** The function segment writer has an unchecked fixed buffer. The internal expansion stores a pointer to a block-local array after its lifetime, then uses the original command's length for the expanded token stream. Several concatenations track the input length when the bounded output cannot hold all input, then use that count for indexed writes. Validate segment capacity, keep expanded storage in scope and stop a command when its complete expansion exceeds capacity.
- **Major, lines 1132–1268, 1753–1781 and 1878–1919.** Token conversion hardcodes a different limit than the passed capacity and can fill the last byte without a terminator. Title rendering uses fixed heuristics instead of output capacity. The default-string loop looks beyond a partial placeholder and leaves output unterminated. Apply a consistent capacity-minus-terminator invariant to the three helpers.
- **Major, lines 1384–1408 and 1518–1609.** Script cleanup enumerates temporary names but passes a bare basename into DOS Delete, so it can delete a similarly named file in the process's current directory. Numbered script paths are opened for truncation and can be reused by an asynchronous invocation. Give each invocation its own script path and bound cleanup to owned files. Synchronous output-window waiting runs even if the command fails to start and only releases the port when the window exists. Publish the completion port, wait only after a successful launch, and release it on every exit.
- **Major, lines 1675–1718 and 1829–1846.** Dummy-file selection passes an uninitialized initial filename, frees requester-owned filename storage before examining or handles a missing name as a success, and destination selection aborts on a successful directory request. Initialize the initial value, use requester data while owned, and require a successful destination selection with a usable path.
- **Caller and verification.** Read `dopusrt-os4`'s completion protocol, `main15.c`'s detached operations and `main17.c`'s custom-dispatch entry. Check multi-command and variable expansions, insufficient output room, malformed markers, cancelled requesters, launch failure and overlapping synchronous/asynchronous invocations.
