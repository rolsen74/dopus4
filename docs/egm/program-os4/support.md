# Program support and source inputs

Baseline `1e34b33`. Each entry records the file's purpose, the checks applied to it, and any issue that needs remediation or verification. The AmigaOS 4 build linked at baseline. The AmigaOS 3 build failed at the compiler flag check.

### `src/Resources.c`

Opens libraries, classes and interfaces in dependency order and closes them in reverse order. The startup failure path needs to call the matching partial cleanup, as recorded in the core review. The only consumers of popupmenu.library are compiled out, yet the table makes both the library and its interface mandatory. Make both entries optional and retain the standard cleanup path.

### `src/about.c`

Builds localized version text and opens the About requester. The formatted text is passed as a second format string, although the requester receives no formatting arguments. Pass it as one literal string argument, using the same TimedDosRequester contract as the general requester.

### `src/arbiter.c`

Owns the progress process and its message exchange. Failed installation leaves stale pointers for quit to free again. Shutdown allocates a command and can wait indefinitely if allocation fails. The receive loop tests the subscription mask instead of the delivered signal mask, and update/close can run after window construction fails. Use stack storage for synchronous commands, clear installation state on failure, and keep signal and window state together. Check shutdown ordering against main20.c.

### `src/assembly.c`

Counts and wraps text and recognizes ANSI or hex input for the viewer. The scanners process an empty input as if it contained data, SmartRead reads past the final byte when looking ahead, and normal text wrapping assumes a nonzero tab size. ANSI line counting also drops a final line without a newline. Keep read bounds explicit, use the buffer's size and correctly sized counters, and check the matching viewer paths.

### `src/chipimage.c`

Defines planar artwork and the audio beep waveform. The uniconify bitmap definition has a flat-array type while its only consumer in main11.c declares a two-dimensional array. Make the definition match the two separate 11×10 two-plane images. Checked the page-corner templates against their five- and three-row blits.

### `src/data.c`

Defines shared runtime state, pools and lister buffers. Compared storage declarations to Extern.h, including path, notification, status, and selection buffers. No independent storage defect confirmed. The arbiter, requester and status consumers are handled in their own entries.

### `src/doerror.c`

Formats DOS errors and renders status text. Without a Skip button, the NULL variadic argument terminates simplerequest before Help can be included. Its optional button numbering also needs to account for the actual buttons supplied. Iconified filename reporting may fetch the main Window's font even when the main window is closed. Preserve the normal status route and keep Help distinct from the existing retry, skip and cancel outcomes.

### `src/getusage.c`

Computes sampled CPU use for the iconified screen. Signed multiplication can overflow across large counter deltas, and each counter is read twice, allowing part of a sample to disappear. Use one read per counter, unsigned differences and wide intermediate arithmetic.

### `src/icondata.c`

Contains default Workbench icon data and the icon-type lookup table. Checked plane and row geometry against the Image descriptors and the four-entry table against the icon type constants. No actionable defect found in the descriptors.

### `src/main1.c`

Bridges application configuration globals to the DOpus library. Default fallback is already handled by readsetup, but the selected bank, drive offset, and validation are refreshed only after a successful file load. Apply the same state setup after both routes and keep readsetup's status contract. The redundant fallback call in main.c is tracked in the core review.

### `src/makelinkdata.c`

Collects a link name and target or accepts them through ARexx. Both success paths immediately report an error and reset the result. GUI mode restores the current directory only when its old lock is nonzero and ignores errors building the link path. Check path assembly, preserve the DOS error across lock cleanup, and restore the old directory even when its lock is zero.

### `src/parentmulti.c`

Walks ancestor locks and presents a parent selector. Table allocation failure leaks the original lock, unchecked NameFromLock can feed invalid data into strlen, and a failed item allocation can leave no valid choice to commit. Use the lister's path capacity and allow OK only with a valid choice. The legacy multi-assign helper is a stub and the expected OS4 replacement needs an API and runtime check.

### `src/popupmenu.c`

Contains the legacy sort popup behind disabled preprocessor blocks. The entry points are no-ops. Checked the startup dependency in Resources.c. Bringing back the legacy sort popup requires a target UI decision and runtime verification.

### `src/protectdata.c`

Edits the eight protection bits and the accompanying mask. Hit testing uses the border width while text is centered inside it, so clicks can toggle the wrong bit or compute a negative shift. Derive the hit region from the displayed text. The caller treats cancel as no change to file metadata.

### `src/reaction.c`

Builds and updates the progress window for the arbiter. The byte gauge can divide by zero for name-only or empty-file updates, and refreshes can run with no open window. Guard the window and gauge, preserve a useful name on percentage-free updates, and avoid overflow when calculating a percentage. Review child ownership when the gauge is hidden.

### `src/remember.c`

Saves and restores in-memory configuration snapshots. It copies 32 bytes of a 64-byte display-width array and stores the signed 16-bit window divider in a char. Use the configuration field widths and whole-array copies. Pattern parse errors should clear derived state instead of leaving partially parsed filters.

### `src/renamedata.c`

Collects a replacement name and controls activation, acceptance, skip and cancel. Verified input gadget storage and the commit-only copies against main22.c. The warning paths are deliberate switch fallthroughs. No actionable requester defect found.

### `src/screendata.c`

Defines screen geometry, tag lists, sliders and linked gadget templates. Traced the 24-entry screen chain and both complete two-entry path and slider chains. No actionable defect found in the initializers.

### `src/searchdata.c`

Collects the search query and flags for file operations and the viewer. Edits are applied directly to the live query, and Cancel copies the edited flags back. This can leave search continuation offsets from the old query. Edit a temporary query and commit the text and flags only on acceptance.

### `src/selectdata.c`

Collects the matching pattern and type for the lister selection operation. Checked the four pattern buffers and Cyclegadget's indexed access. The dialog intentionally remembers patterns by field and the caller applies selection only on acceptance. No independent defect confirmed.

### `src/strstri.c`

Finds a case-insensitive substring. It subtracts lengths in the unsigned strlen type before assigning to a signed int. Check the lengths before subtraction and keep length arithmetic in size_t. Preserve the empty-needle match.

### `inc/DOpus_Flags.h`

Holds internal bit flags, UI modes, and operation statuses. Checked that the duplicate replace value is context-specific and the file-scope font IDs fit the shared font table. No actionable defect confirmed.

### `inc/DOpus_Functions.h`

Defines command IDs, custom function markers, and ARexx status selectors. Checked that commands and serialized markers are treated as stable values by dispatch, and that the repeated 256 flags are used by different functions. No actionable defect confirmed.

### `inc/DOpus_Structures.h`

Defines in-process lister, command and configuration records. RememberData uses the obsolete byte-sized display widths and window divider noted in remember.c. The snapshot is allocated using sizeof and stays in process, so changing these members does not change configuration-file layout.

### `inc/DirectoryOpus_rev.h`

Defines packaged version text and numeric components for about.c. Checked consistency among the numeric components and three-part tags. The two-part legacy tag is a separate convention. No version bump was requested.

### `inc/Extern.h`

Declares shared runtime and UI storage. Checked declaration shapes against data.c, screendata.c, resources, and locale data. No independent defect confirmed. The mismatched bitmap declaration lives in main11.c and chipimage.c.

### `inc/Protos.h`

Declares the C contracts across program translation units. Update shared signatures together with callers when remediation changes an argument contract, including the wild rename destination capacity. Rebuild all units against the header.

### `inc/arbiter.h`

Defines the command payload used within the program's progress process. Checked that Exec embeds its message header at offset zero and that the command and counters match producers. No independent layout change needed.

### `inc/launchexternal.h`

Defines external module startup messages and ownership flags. Checked it against the Workbench startup structure and the external launcher; launch/cleanup behavior is reviewed under launchexternal.c. No independent declaration defect confirmed.

### `inc/searchdata.h`

Defines eight indices for the viewer's requester palette. Checked the indices against the requester consumer and the viewer's matching palette storage. No actionable defect found.

### `inc/view.h`

Defines the state shared by viewer loading, scrolling and search. Input sizes use 64-bit fields while viewport offsets are signed 32-bit. The viewer must enforce its supported input size before relying on narrower offsets. Keep that contract in view.c and verify the scanners use the actual buffer extent.

### `sd/DOpus_Strings.c`

Builds the default text table and loads catalog text via dopus.library. The library currently closes a catalog while the application still holds its strings. Fix catalog ownership at the loader boundary. Correct localized shortcut character conversion in the source template and regenerate this file.

### `sd/DOpus_Strings.h`

Declares generated catalog IDs and shared string storage. Compared generator output and checked contiguous runs used by requester labels. No independent generated-header change needed.

### `sd/DOpus_Strings_c.sd`

Is the source of the generated string loader and keyboard shortcut function. tolower requires an unsigned character or EOF, including when a catalog uses high-bit bytes. Correct the source template and confirm regeneration.

### `sd/DOpus_Strings_h.sd`

Generates the C catalog ID declarations. Compared generated header output with the tracked header. No actionable template defect found.

### `sys_aos3/DOpus4.h`

The AmigaOS 3 platform header is a stub that includes only string.h and an incorrectly located Protos.h. The common sources call OS4 interfaces throughout. The advertised target requires a separate compatibility port beyond makefile flag repair.

### `sys_aos4/DOpus4.h`

Aggregates OS4 SDK headers, scalar aliases, and shared limits. Checked include order and array consumers. The word-boundary macro passes signed characters to ctype for non-ASCII text. Convert to unsigned char and preserve the existing delimiter behavior.

### `makefile`

Builds every C translation unit and generates catalog sources with FlexCat. Object prerequisites omit the generated header on the first parallel build, and clean deletes checked-in generated files. The common compiler flags also include options rejected by VBCC and obsolete STABS on the current GCC. Express the header dependency and scope debug/diagnostic flags to GCC.
