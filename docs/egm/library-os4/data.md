# DOpus library configuration, storage and data review

Reviewed the current working tree, including the existing staged configuration reader and writer changes. This source review covers the 21 library files below. Line numbers refer to the reviewed versions. AmigaOS runtime checks remain pending.

### `AssignGadget.c`

**Major, lines 63–99.** Assigns or clears one button's owned name and command. The implementation returns `void` while the public interface and vector declare `int`. It trusts both slot indices, creates a bank at the wrong index for a skipped bank, and releases old strings before replacement allocation succeeds. Keep the public return type and the `(STRPTR)-1` unchanged-field convention. Accept an existing bank or its immediate successor, reject invalid slots, and commit both strings and any new bank after successful allocation.

### `AssignMenu.c`

**Major, lines 62–80.** Assigns or clears a menu item's owned name and command. The implementation returns `void` through an `int` interface, trusts the item index, and can erase an existing field when allocation fails. Stage allocations before replacing either field, validate the index, and report success or failure through the existing return type.

### `CheckConfig.c`

**Lines 56–72.** Clamps the slider height to 5–49 and width to 8–108. A null configuration holder is dereferenced before the existing check for its `config` member. Check both. The only internal caller runs this after loading the editor's configuration.

### `CheckExist.c`

**Major, lines 58–98.** Uses `ExamineObjectTags` while suppressing DOS requesters. It narrows the native file size to the legacy signed `int` output and leaves the output untouched on lookup failure. The print requester reads that output on a failed lookup. Initialize the output, mark unrepresentable sizes explicitly, and make size-dependent callers handle failure and large files. Preserve the file, directory and absent return classifications.

### `DefaultConfig.c`

**Major, lines 61–78, 246–369.** Attempts an installed defaults file and falls back to compiled settings. On the fallback, old scalar fields survive because only selected members are written. Allocations can fail and leave a partial configuration while the function returns success. The filetype recognition and function copies pass `strlen(source + 1)` as capacity even though the allocation uses `strlen(source) + 1`, truncating the compiled definitions. Stage the fallback in a cleared configuration, keep it only after the required allocations succeed, and copy full definitions including their terminators. Preserve successful reads of installed defaults.

### `DefaultConfig.h`

**Lines 29–517.** Contains the default button, menu, filetype and key tables. The `New File` reverse button command lacks the comma before the next string initializer. The compiler joins it to the following empty string, so subsequent empty entries shift and the implicit tail entry becomes NULL. Insert the comma to keep the parallel arrays aligned. The archive, document and fallback recognition entries depend on the complete strings described in `DefaultConfig.c`.

### `FileRequest.c`

**Major, lines 98–120, 194–209 and 240–252.** Adapts the legacy file, drawer and font requester to ASL. `DFRF_MULTI` is read when harvesting results but never passed to ASL, and allocation failures can publish a partial array. The consumer in `program-os4/src/custom.c` dereferences its NULL terminator as a string. Enforce the requested selection mode, build the complete pointer-sized array in temporary ownership, and update the consumer's sentinel checks. Prepare initial file and drawer names in local storage so cancellation leaves the caller's fields intact. Check single-file, drawer-only, save, font, cancel and multi-file selection on target.

### `FindSystemFile.c`

**Major, lines 79–150.** Resolves files by current context, DOS segment and per-type installed directory. A missing module takes a retry path that indexes the uninitialized library `string_table`, and the function indexes `look_dirs` without validating the public type argument. Validate type and output capacity, check path construction before claiming success, and use initialized labels for the retry requester. Keep its temporary gadget labels on the stack so independent requesters can run safely.

### `FreeConfig.c`

**Major, lines 58–116.** Releases the fixed configuration's owned strings and the separate bank, hotkey and filetype allocations. The implementation returns `void` through an `int` interface. Its early return skips the independent lists when no fixed configuration pointer is present. Preserve the fixed allocation as caller-owned, clear all released fields, and return a defined status through the public interface.

### `FreeStringFile.c`

**Major, lines 57–91.** Cleans up the locale catalog reference and string table. The implementation returns `void` through an `int` interface and can drop string storage while catalog cleanup still needs to be retried if interface acquisition fails. Match the interface, preserve the current allocations when teardown cannot close an open catalog, and clear the associated buffer size after freeing it.

### `GetDevices.c`

**Major, lines 73–118.** Enumerates device and assign names for drive shortcuts. Both loops replace the copied name with `:` via `strlcpy`, so the shortcut label and target lose their device names. Append the colon after copying and skip names that cannot fit. Handle failure to acquire a DOS-list lock before advancing or releasing it. Keep device shortcuts followed by assigns, each group sorted by label.

### `GetWBScreen.c`

**Major, lines 57–65.** Copies a `Screen` while briefly holding the default public screen lock. Failure leaves the caller's output uninitialized. The copied font and other screen pointers are borrowed, and `OpenDORequester.c` dereferences them after release. Initialize failure output and keep a public-screen lock through any requester setup that depends on its pointers. The requester repair belongs to the UI review.

### `ReadConfig.c`

**Major, lines 84–148, 361–378, 445–459 and 622–635.** Reads the packed configuration and typed records into temporary owned state, then publishes them on success. Its oldest-version requester indexes the uninitialized library label table. Fixed character fields from the main configuration and some legacy filetype and hotkey records are subsequently treated as C strings before confirming termination. Guarantee termination at record boundaries while retaining the 30-byte legacy auto-directory split. Revalidate the version and magic in the same fixed header snapshot used for parsing. Preserve the existing staged ownership and the bundled version-10022 layout.

### `ReadStringFile.c`

**Major, lines 67–113.** Builds the lookup table from default IDs and optional catalog translations. It takes table capacity and IDs from `StringData` but never checks count, the default table pointer or individual IDs. Reloading into an existing table can leave omitted slots pointing into the previous closed catalog. Build a cleared replacement before closing an old catalog, bound all IDs and allocation arithmetic, and leave the existing lookup usable on a failed reload. Preserve default strings when catalogs are absent or too old.

### `SaveConfig.c`

**Major, lines 142–225 and 248–303.** Stages replacement files next to their destination and writes native configuration records. Writes include live pointer values in menu, drive, bank, filetype and hotkey records even though the reader rebuilds those fields. It also accepts strings larger than the reader's limit. Clear pointer bytes in temporary copies of the packed records while maintaining the current file layout. Keep the write and read string limits synchronized. Preserve the previous file if an ordinary write, close or rename fails. A failed restoration can leave the prior file in the staging directory and requires target testing.

### `SearchPathList.c`

**Major, lines 68–119.** Looks in the current directory and then follows CLI search paths. It treats unchecked `NameFromLock` and `AddPart` operations as valid lookups and can return a truncated result. Validate the output arguments, skip paths that DOS could not construct completely, and return success only for a complete path that locks successfully. The process lifetime around the foreign CLI path traversal needs AmigaOS verification.

### `data.c`

**Lines 32–40.** Holds the immutable cycle, checkmark and glass templates. Their word counts match the drawing heights and one-word pitch. The name declarations in drawing consumers lack the definitions' `const` qualifier. Use matching declarations at the rendering boundary.

### `extras.c`

**Major, lines 114–154, 179–198, 280–308 and 343–502.** The configuration string routines need a shared size contract. The filetype insert helper mishandles a list whose current first and only entry is `Default`. The renderer reads an optional selection flag beyond the last list item when it paints blank rows, and its stack row buffer relies on a column limit that `AddListView` can bypass for checkmark lists. Bound render lengths and item accesses. Validate image dimensions and plane count before computing planar storage, and release partial allocations without freeing earlier resources owned by the caller. Initialize the library's requester labels here for all consumers.

### `extras.h`

**Lines 35–102.** Declares library-private requester strings and helpers. Make the requester labels immutable and shared. Declare the configuration string size limit at this boundary so the reader and writer agree. Keep the declarations and implementations paired.

### `StampToStr.c`

**Lines 62–115.** Delegates day and date formatting to DOS and renders a custom 12-hour or 24-hour time. The normalization leaves exactly 1440 minutes and 3000 ticks unadjusted, producing an out-of-range hour or second. Avoid using the date output after a failed DOS conversion, and preserve the existing 12-hour suffix convention for regular timestamps.

### `StrToStamp.c`

**Lines 57–59.** Delegates date and time parsing directly to DOS and returns the DOS result. The public wrapper can reject a null input before calling DOS. Calendar parsing remains owned by DOS.

## Remediation and verification

- Assignment methods now return the interface's declared status and preserve existing strings if replacement allocation fails. Built-in defaults commit only after the gadget, menu, drive and filetype setup succeeds. The existing initial menu metadata is retained.
- Configuration reads terminate fixed-width text at the record boundary and recheck the loaded header. Writes preserve version-10022 record sizes and clear pointer fields before serialization. Strings that exceed the reader's existing 4096-byte field capacity cause the staged save to fail.
- File requesters submit ASL's selection mode and publish multi-file results only when the complete array is available. Each entry retains its selected drawer so a command can use it from another working directory. The program consumes the NULL terminator directly, and the print module handles a missing or unrepresentable size without using it for allocation.
- The library's built-in requester labels have immutable defaults. Catalog reloads validate default IDs and publish a new lookup table after completing the load. The program and module loaders already take the current table pointer after a successful load.
- Path lookups validate output capacity. Device enumeration appends the colon and publishes a complete shortcut set. Screen setup reads the default screen's font height while the screen is locked, and the requester uses a held public screen. Image storage, list row bounds, bitmap declarations and date wrappers have corresponding source fixes.
- Twenty-three library C files and three affected caller C files cross-compiled with AmigaOS PowerPC GCC 13 without a legacy `STR` compiler override. `git diff --check` passed. The review did not execute AmigaOS requester, catalog or filesystem flows, including concurrent configuration saves, rollback after a failed rename and legacy CLI search-path ownership.

The application opts into complete paths for multi-file command arguments. Existing callers that pass only `DFRF_MULTI` still receive basenames. A host check verified both modes, including the selected file's own directory lock and the ASL drawer fallback.
