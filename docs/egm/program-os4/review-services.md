# OS4 service source review

Each entry records the service's purpose and entry points, the contract checked, the review finding and disposition, and the remaining verification. The review uses the EGM zoom-out, comprehension, critique, integration, and readiness phases. It uses [the service inventory](services.md) as the baseline and includes fixes already present in the working tree at the start of review.

## `archive.c`

- **Purpose and contract.** `readarchive()` builds a lister from XAD file entries. `unarcfiledir()` extracts an individual entry for another command, and `extractarchive()` reports whole-archive success to the operation dispatcher.
- **Major, fixed.** Disk fallback transfers XAD ownership only to a successful replacement and leaves that object live. Lister construction checks the member-name prefix without crossing the end of either string and excludes empty or overlength components.
- **Major, fixed.** Temporary extraction uses the stored archive pathname as its prefix and checks destination joins and caller capacity. Whole-archive extraction verifies relative member paths, rejects link members, handles XAD's skip and abort responses, and reports unsuccessful extraction. Existing filesystem links and filesystem changes during extraction still depend on the target filesystem and XAD.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify archive browsing and disk fallback, temporary extraction from nested entries, overwrite and skip handling, and cancellation on AmigaOS 4.

## `buffers.c`

- **Purpose and contract.** This file manages lister history and sends custom-list selection events. Cached filesystem listers can be reused, and an archive lister owns its XAD resources.
- **Major, verified in working-tree changes.** Path replacement retains the full suffix and rejects overlength results. Lister lookup keeps lock comparison local to each candidate and honors the destination pane. Copying regular listers releases an old archive, and copying archive listers reopens their path so the destination owns its resources.
- **Major, fixed.** Custom-list requests use a separate reply queue and preserve pending ownership after cancellation. ARexx dispatch reaps late replies. Normal Quit reports outstanding replies before teardown, so the app stays usable while a handler owns a pending message.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify cached cross-pane import, archive-lister copy, custom-list clicks, and cancellation followed by a late handler reply.

## `complete.c`

- **Purpose and contract.** Tab completion queries and caches matching directories for each lister. A successful completion must fit in the lister's 256-byte path storage.
- **Major, fixed.** Current working-tree changes already protect the scratch path and publish the completed path only after a successful join. The review also prevents truncating the match prefix or candidate names, excludes impossible joins from the cycle, and discards a canceled partial scan.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify an empty prefix, a path at capacity, cycling both directions, and cancellation followed by another Tab.

## `dirtree.c`

- **Purpose and contract.** The directory tree renders recursive directory results as custom lister rows, each with a display string and a pathname used for activation.
- **Major, fixed.** Current working-tree changes require all three allocations, keep depth local to a build, and reject failed joins. The review adds a full display-string bound check and clears the pointers after release. A failed tree build may leave rows produced before the failure.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify nested rows, allocation failure, path and display limits, and cancellation followed by a second tree build.

## `dopusfunctions.c`

- **Purpose and contract.** The internal function table supplies command aliases and a null terminator to ARexx dispatch. The Modify table order matches the attribute handlers.
- **Finding.** The name and attribute tables align with their consumers. The former global search-result fields were removed as part of the stateless search change shared with `main19.c` and `view.c`.
- **Readiness.** OS4 cross-compiler syntax check passed. Command-name and alias compatibility should be checked when exercising ARexx dispatch.

## `iffload.c`

- **Purpose and contract.** The picture command displays a datatype bitmap. It shares the dismissal loop with font preview and distinguishes success, abort, and an unavailable picture.
- **Major, fixed.** The existing screen, attribute, and object cleanup guards were retained. Window-open failure leaves the unavailable result, and picture preview requests keyboard events supported by the dismissal loop. The loop handles Escape from both raw-key and vanilla-key entry points and processes messages that arrive before its first wait.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify invalid pictures, failed window acquisition, and Escape and mouse dismissal in both modes.

## `launchexternal.c`

- **Purpose and contract.** ConfigOpus and DOpus_Print receive Workbench startup resources and return them in a startup reply. Their parent may cache application-loaded segments according to configuration.
- **Major, fixed.** Launcher setup validates process creation and initializes the startup result before failure paths. Resident usage counters use the same semaphore for acquiring and releasing a reference. Cached segment flags govern unloading.
- **Major, fixed.** ConfigOpus waits for either registration or completion and processes an early startup reply without discarding live job data. Removing the fixed polling deadline prevents a slow but otherwise valid launch from losing its parent. A child that neither registers nor replies leaves the launcher waiting. Reloading configuration reuses existing preload segments and unloads the print cache when disabled.
- **Major, fixed.** The viewer's print job uses independent segment ownership and the actual print path field size. A viewer break signal now reaches DOpus_Print, while the parent keeps serving IPC until the startup reply. The module cancels its requesters and drains aborted printer-device I/O.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify module startup failure and delayed registration, the two preload options, concurrent viewer printing, and paths longer than 255 bytes.

## `recurse.c`

- **Purpose and contract.** This file deletes descendants, accumulates bytes and disk blocks, and searches for filenames. The caller treats zero deletion status as permission to attempt the root and a stop result as an incomplete byte count.
- **Major, fixed.** Delete uses one owned path per entry, propagates child results, handles protection using that path, and updates the deleted-byte total only after success. It avoids traversing directory links and distinguishes incomplete and canceled scans from a successful traversal.
- **Major, fixed.** Byte counting stops on failed contexts and enumeration, avoids recursing into links, and bounds totals according to the existing signed lister byte and fit counters. Filename hunt retains the same current-directory basis for its joined paths, avoids traversing links, and propagates context and path-join failures.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify protected files, nested aborts, directories with skipped members or links, incomplete reads, and scans close to capacity.

## `rexx.c`

- **Purpose and contract.** The ARexx port dispatches script commands, forwards unhandled commands, and serves requests from the print module. The forwarding path owns the original request until it relays a reply.
- **Major, fixed.** Missing input and failed dispatch to an external host return the no-command result. Forwarding requests string results when required and releases returned strings while relaying numerical error details separately. Dispatch records active requests so nested shutdown replies exactly once. Numeric conversion accommodates a signed 32-bit value.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify host absence, returned strings, returned errors, maximum pending requests, nested dispatch, and shutdown. An external host that retains a request indefinitely can still leave pending IPC.

## `select.c`

- **Purpose and contract.** Mouse and pattern selection maintain per-lister selection state and optionally invoke a source file action when switching panes.
- **Major, fixed.** Current working-tree changes reject out-of-range rows, clamp drag scrolling to reachable offsets, and match long custom text without a bounded uppercase scratch copy. The review keeps the destination active and the source entry selected when no cross-pane file action matches. Invalid date ranges exit before comparing timestamps. The Intuition call uses ABI-compatible time variables.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify dragging in short listings, clock pause and resume, invalid date and wildcard input, long custom text, and cross-pane activation with and without a matching action.

## `tasks.c`

- **Purpose and contract.** The hotkey task handles Commodities events, and the clock task owns a repeating timer request. Main-task senders use their command ports only when published.
- **Major, fixed.** Startup validates task-local allocations and device access before publication. Shutdown drains resources before acknowledging quit, and clock ticks consume the completed IO before submitting it again. The owner can delete a hotkey task even if setup failed before publishing a port.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify repeated ticks, pause and resume, and early failure of each port or timer device.

## `view.c`

- **Purpose and contract.** The viewer starts a child process, loads a file within its signed offset limits, and displays, searches, or prints text, ANSI, and hex data. Parallel viewers own separate display objects and status text.
- **Major, fixed.** Launch and load handle incomplete resource acquisition and process startup without releasing live arguments. Load accounts for actual bytes read, and display cleanup releases each view's owned resources.
- **Major, fixed.** Rendering, scrolling, page and percentage jumps, printing, and search use consistent row bounds. Short hex rows read only their available bytes. Text printing sends the visible byte range, tab expansion consumes input and emits output separately, and the wheel payload is copied before replying. Search uses per-call result storage.
- **Major, fixed.** A lister's archive status no longer makes the viewer delete a path. The extraction callers own the temporary file. The synchronous dispatcher reports viewer setup and DOS read failures, including the child's DOS error. Viewer shutdown waits for child death and cancels internal dialogs with a break signal.
- **Readiness.** OS4 cross-compiler syntax check passed. Verify synchronous and asynchronous launch failure, multiple viewers and close, empty and large files, short hex rows, EOF with and without newline, wide text with tabs, wheel and percentage navigation, and final-page printing in AmigaOS 4.
