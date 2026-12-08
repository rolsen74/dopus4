# Program support source review

These file-by-file notes reassess the saved support review against the current tree. The review follows resource ownership and operation results through the C call sites. Compiler results and any remaining target checks are recorded in the review index.

| Source | Finding and disposition |
| --- | --- |
| `src/Resources.c` | Both popupmenu entries already have the optional flag. Checked that missing optional interfaces are skipped and that startup calls partial cleanup. |
| `src/about.c` | The current working tree passes formatted version text as a literal string argument to the requester. |
| `src/arbiter.c` | Installation left stale handles, shutdown could block after command allocation failure, and the worker tested subscribed signals instead of delivered signals. The fix uses a synchronous stack message and closes the progress window on shutdown. |
| `src/assembly.c` | The text and SmartRead scanners assumed nonempty input, SmartRead looked past the end, and ANSI omitted the final unterminated row. The scanners now guard empty input and classify SmartRead data before modifying it. Wrapping preserves long words and counts a final ANSI row without a newline. |
| `src/chipimage.c` | The current working-tree definition matches the consumer's two separate uniconify bitmaps. Checked the page-corner dimensions against the blits. |
| `src/data.c` | Compared runtime lists, buffers, and names with their declarations and the lister and status consumers. No independent storage defect confirmed. |
| `src/doerror.c` | A missing Skip argument truncated the button list before Help, and filename status could read the main window while iconified. The requester dispatch now uses the Help button's actual position and filename status uses the iconified route. |
| `src/getusage.c` | The current working tree uses one read per counter, unsigned deltas, and a wide sum. |
| `src/icondata.c` | Checked planes and rows against Image dimensions and icon indices against the type constants. No actionable defect found. |
| `src/main1.c` | The current working tree validates configuration and resets the active bank and offsets after either a successful read or the default fallback. |
| `src/makelinkdata.c` | Both successful paths discarded success. Cleanup could overwrite the error or skip restoring the previous directory. Link creation now records the operation result and restores the previous lock, including the zero-lock case. |
| `src/parentmulti.c` | Allocation failure could leak the initial lock, and path conversion and row selection were unchecked. The fix frees the lock, skips unavailable paths, and requires a valid row. The existing OS4 multi-assign helper is a stub and remains a target feature gap. |
| `src/popupmenu.c` | The legacy implementation is disabled and both entry points are no-ops. The startup dependency is optional. Restoring the legacy popup is an interface change. |
| `src/protectdata.c` | The protection mask hit region used the outer box and allowed out-of-range shift counts. It now follows the rendered eight-character text. |
| `src/reaction.c` | Progress updates could use a closed window, and name-only updates could divide by zero. The fix guards the window and gauges, handles empty totals, and only creates a byte gauge for modes that use it. |
| `src/remember.c` | The current working tree copies the full display-width arrays, stores the original divider type and clears failed pattern results. |
| `src/renamedata.c` | Checked requester storage, activation, acceptance and the skip and cancel outcomes against the rename caller. No actionable defect confirmed. |
| `src/screendata.c` | Traced the 24-entry screen chain and the two-entry path and proportional gadget chains. No actionable defect found. |
| `src/searchdata.c` | Edits were applied to live search text and flags on Cancel. Edits now use requester-local storage and commit together on acceptance. |
| `src/selectdata.c` | Checked the four pattern buffers and Cyclegadget indices. Remembering the individual pattern fields is existing behavior. The caller applies selection only on acceptance. |
| `src/strstri.c` | The current working tree checks both lengths before subtraction and preserves the empty-needle match. |
| `sd/DOpus_Strings.c` | Checked table ownership against the library loader. A translated string pointer must stay valid for the loaded catalog's lifetime. The library now retains the successful catalog until reload or teardown. |
| `sd/DOpus_Strings_c.sd` | Shortcut conversion now passes an unsigned character to `tolower`. The C output is regenerated from the template. |
| `sd/DOpus_Strings_h.sd`, `sd/DOpus_Strings.h` | Checked the generated catalog identifiers and their order. No independent header change needed. |

All project C translation units in `src/` used a legacy include prologue. They now use the required prologue and the shared `src/GlobalData.h`. The relevant headers and makefile were checked as compilation inputs. The existing AmigaOS 3 header is a compatibility stub, and the sources use OS4 interfaces throughout.

## Shared compilation inputs

| Input | Check and disposition |
| --- | --- |
| `src/GlobalData.h` | Provides the shared source include, including the OS-selected declarations, version definitions, and the errno constants used by numeric conversion. The XAD compatibility definition precedes the SDK headers. |
| `inc/DOpus_Flags.h` | Checked operation, selection, and UI bit flags against their consuming groups. No independent mismatch confirmed. |
| `inc/DOpus_Functions.h` | Checked command numbering and the shared ARexx and custom-command markers against dispatch. No independent mismatch confirmed. |
| `inc/DOpus_Structures.h` | Verified the saved configuration snapshot uses the current field widths. Added an explicit search result record for viewer searches. |
| `inc/DirectoryOpus_rev.h` | Checked the packaged version identifiers. No version bump was needed. |
| `inc/Extern.h` | Removed unused shared search output declarations after callers moved to per-search results. |
| `inc/Protos.h` | Updated declarations for wildcard rename, date validation, configuration load, deferred ARexx replies, viewer teardown, and per-search results with their consumers. |
| `inc/arbiter.h` | Verified the message layout embeds the Exec message header first and matches progress command producers. |
| `inc/launchexternal.h` | Checked ownership and launch flags against the external module handshake. No independent header defect confirmed. |
| `inc/searchdata.h` | Checked color table indices against the search requester and viewer. |
| `inc/view.h` | Moved viewer gadget metadata and lookup storage into the per-view record. Signed-offset bounds are enforced before loading and again before committing wrapped text. |
| `sys_aos4/DOpus4.h` | The current working tree passes an unsigned character to word-boundary classification. The shared source header preserves platform include selection. |
| `sys_aos3/DOpus4.h` | The alternate target fails at its missing `Protos.h` include. It also lacks the OS4 interface definitions used throughout this program. Building on OS3 requires a compatibility port. |
| `makefile` | Verified parallel source compilation and generated-header prerequisite tracking. The current working tree separates GCC flags from the alternate compiler and preserves tracked generated files on clean. |
