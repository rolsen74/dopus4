# Core OS4 source review

This review covers each assigned source file under `program-os4/src/` and records whether the working tree already addressed earlier findings, which defects were corrected, and which behaviors still need an AmigaOS run.

## `main.c`

- **Major, verified in the starting tree.** Startup preserved the last valid Workbench path on a failed lock-name lookup, guarded the NIL handle, and required all five memory pools. Font fallback released rejected font handles and checked the diskfont interface. Configuration reload retained one locale and bounded the language copy.
- **Major, fixed.** Docky registration could leave the application without a message port while iconification continued to use the Docky route. Startup now unregisters an incomplete registration and permits Workbench app icons. Drag setup now checks the actual bitmap depth and planar bitmap flag and skips a zero-width raster.
- **Major, fixed.** A reload could retain the previous help text when neither localized nor fallback help was available. It now clears stale records and reports whether a requested configuration loaded. The configuration loader still installs defaults on a failed or missing configuration.
- **Runtime checks.** Start from the shell and Workbench, repeat configuration reload, check fallback help and font substitutions, and test drag entry on planar and high-color screens.

## `main2.c`

- **Major, verified and extended.** The working tree already preserved abort and DOS enumeration errors and committed the expanded path after a successful conversion. Early lock and archive failures now mark the lister incomplete, too. Enumeration uses the same lock as the directory metadata lookup and explicitly requests the fields the lister reads. Comment and link display handles absent strings, and entry creation passes the owner and group returned by DOS.
- **Runtime checks.** Scan an empty directory, fail a lock and a directory context, interrupt a partial read, and check buffer reuse and link display.

## `main3.c`

- **Major, fixed.** Archive root navigation now tries successively shorter names in scratch storage, preserves the volume separator, and leaves the original name intact if no candidate can be locked.
- **Major, fixed.** Entry allocation now releases an incomplete custom entry before linking it. This keeps totals and linked-list membership in agreement. The working tree already handled absent comments consistently when inserting and sorting buffer-list entries.
- **Major, verified and extended.** Decimal and hexadecimal comparisons use digit spans and retain leading-zero preference. Hexadecimal mode groups names with numeric prefixes so comparisons with punctuation and other names produce a consistent order.
- **Verification.** Host checks exercised long decimal prefixes, leading zeros, mixed names and hexadecimal prefixes. Archive navigation and allocation failure still require AmigaOS validation.

## `main4.c`

- **Major, fixed.** Directory creation validates the combined path before creating a directory and checks the optional icon name in a separate buffer. Lister validity checks now inspect the path text and first entry.
- **Major, fixed.** Icon operations strip a terminal, case-insensitive `.info` suffix. The source probe follows the same rule, failed icon reads provide an error, and temporary default-tool substitutions are restored before the disk object is freed.
- **Major, fixed.** `readfile` sizes the opened stream, checks the allocation and read limit, initializes output arguments, and discards an incomplete read.
- **Runtime checks.** Create directories and icons with long paths, test names containing interior and terminal `.info`, and exercise zero-length, short and failed file reads.

## `main5.c`

- **Major, fixed.** The copy path checks all read and write counts, the final source size, and the destination close result, including for empty files. Copies finish in a private staging directory before replacing the destination. On a replacement error they attempt to restore the previous file. If restoration fails, the previous copy remains in the staging directory under `previous`. DOS handlers need to support creating a temporary directory and renaming within the destination volume. File metadata setters retain their existing best-effort behavior. Encrypted copies use the same path and distinguish cancellation from success.
- **Major, fixed.** Wildcard replacement requires a complete case-insensitive source match and equal capture counts. It chooses the shortest capture compatible with the rest of the source pattern and refuses output that exceeds the supplied buffer size. Both `main22.c` callers pass their capacity.
- **Verification.** Host checks covered complete and partial matches, missing literals, multiple and adjacent captures, zero-length captures and output limits. A DOS mock verified replacement, short reads and writes, failed close and final rename, cancellation, and empty files. Repeat those checks on AmigaOS file systems.

## `main6.c`

- **Major, verified and extended.** The working tree already freed a notification request on `StartNotify` failure and cleared the handle during shutdown. A failed allocation now clears the cached request name so notification setup can retry. Gadget hit testing checks cell dimensions, then bounds the row and column separately.
- **Major, fixed.** ARexx renaming uses the stable shared port-name buffer and checks for name collisions before removing and publishing the port. The startup allocator now supplies that buffer without making a private copy.
- **Runtime checks.** Fail allocation and registration in turn, retry after a path change, test gadget drop areas without a visible bank, and find the ARexx port before and after a rename.

## `main7.c`

- **Major, fixed.** AHI cleanup releases playback, signals, the interface, the device and auxiliary objects in ownership order. The completion hook uses the SDK's hook signature and tracks the initial callback per channel. AHI looping sets the loop sound explicitly. Stereo playback preserves channel order and converts the IFF pan scale before passing it to AHI. AHI sound-loading errors fall back to the legacy device. The device fallback keeps two bounded requests queued per channel and aborts or waits for outstanding requests during teardown.
- **Major, fixed.** 8SVX playback validates the FORM extent, chunk sizes and pad bytes, sample headers, compression size and stereo alignment. Other files retain raw playback. Datatype playback disposes its audio object before releasing the completion signal and reports a signal-allocation failure.
- **Runtime checks.** Play raw, mono, stereo and Fibonacci-delta audio. Repeat with AHI unavailable and stop playback during device I/O. Verify uninterrupted playback across the legacy device's chunk boundaries. [AHI autodocs](https://www.lysator.liu.se/ahi/v4-site/files/ahi/doc/ahi.html) [IFF 8SVX stereo extension](https://amiga.net.au/files/Tech_Amiga/Commodore_EA_IFF_85_Standard.pdf)

## `main8.c`

- **Major, verified in the starting tree.** Executable classification now requires a full four-byte signature, and directory prompts use the actual written prefix length.
- **Major, fixed.** The replace dialog retains all buttons with long translations. A rename entered through that dialog is applied only after checking that the component is valid and fits the destination buffer.
- **Runtime checks.** Try an unreadable or short executable, a localized replace prompt and invalid, existing and valid replacement names.

## `main9.c`

- **Major, verified and extended.** Invalid allocations, locks, queries and block sizes return initialized results. Disk arithmetic now handles unsigned counters without wraparound, clamps results to the existing signed output types and checks the duplicate lock before identifying RAM.
- **Runtime checks.** Compare normal and RAM volumes and simulate failed or inconsistent capacity reports.

## `main10.c`

- **Major, fixed.** Requester centering uses defined geometry when the Workbench snapshot is unavailable. Screen cloning checks the snapshot and bitmap before reading them and has a standard high-resolution fallback.
- **Major, fixed.** Unique port creation bounds both candidate formats, releases `Forbid` on all exits, and publishes the selected ARexx name. Startup treats port allocation failure as a startup error.
- **Runtime checks.** Test requester placement without a public screen and start multiple instances with conflicting reply and ARexx port names.

## `main11.c`

- **Major, fixed.** Iconification holds the public screen while deriving window geometry and supplies a fallback font and dimensions. It opens the clock timer before issuing asynchronous I/O, frees the timer port on failure, and falls back to a stationary title. Clock text appends use the local buffer capacity.
- **Major, fixed.** The iconified event loop guards Docky port availability and checks Workbench drop paths before running gadget or filetype actions.
- **Runtime checks.** Try each iconification mode, missing screen and timer resources, long localized clock titles, and Workbench drops.

## `doidcmp.c`

- **Major, fixed.** Wheel handling copies the signed delta before replying to the Intuition message. It ignores events without a usable payload or vertical delta.
- **Major, fixed.** Docky wait and dispatch check the actual port. Workbench drops validate path construction before opening a lister or invoking a program action. DOS notifications are matched against live request handles without dereferencing a returned request pointer.
- **Runtime checks.** Scroll both directions, deliver an empty wheel event, exercise a failed Docky registration, and drop files and volumes on listers, gadgets and the status region.

## Verification

The PowerPC AmigaOS compiler compiled all twelve reviewed translation units with no diagnostics. Host harnesses passed wildcard rename, numeric filename ordering and copy staging cases with address and undefined-behavior checks. AmigaOS runtime tests remain open.
