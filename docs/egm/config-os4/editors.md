# ConfigOpus editors review

The review covers `config-os4/main1.c` through `main5.c`. Findings come from read-only source tracing. Build and runtime verification are recorded separately.

## main1.c

The operation and system screens edit shared configuration, create temporary gadgets and lists for subsections, and use an undo snapshot on Cancel.

- Major. Reopening Format initializes the sort selection and size and reverse-sort checkboxes from the previous lister before resetting the lister index to left. Set the index before initializing the controls. Verify with two listers configured differently. See lines 293–335.
- Major. System capture and middle-button changes update the live hotkey filter, while Cancel restores shared configuration without notifying it. Clear also writes raw code zero even though the runtime disables the filter with all bits set and zero qualifiers. Notify on restoring the snapshot and use the runtime’s clear sentinel. See lines 444 and 547–599 and `program-os4/src/tasks.c:413`.
- Major. Operation Load and Defaults clear the active subsection index without resetting the associated pointers, and remove Format gadgets without freeing their borders. Reset subsection state during teardown. See lines 69–89.
- Nit. The icon preview fill uses the vertical offset for its left edge. Use the existing clip rectangle coordinates. Verify with unequal offsets. See lines 1030–1035.

Also reviewed list setup, requester commits, and display length normalization.

## main2.c

The gadget editor changes linked banks. The menu editor changes fixed-size menu strips and maintains selection and scroll state.

- Blocker. Copy Bank allows its source to be selected as the destination and releases the source strings before copying. Treat self-copy as a no-op, and stage copies of distinct banks before replacing any existing data. See lines 352–380 and `main.c:1245`.
- Major. Rows writes shared configuration, but the Gadgets undo snapshot covers only banks. Save and restore the row count on Cancel. See lines 162 and 441 and `main.c:1034`.
- Major. Copy Menu overwrites the destination’s owned string pointers. Stage the complete copy, then release the old strip and commit. Verify independent strings and unchanged destinations on failure. See lines 888–898.
- Major. Menu sorting compares only the first pointer-sized portion of each name. Compare complete names case-insensitively and place empty entries after named entries. See lines 1177–1193.

Also reviewed bank navigation and insertion, menu item shifting, paint state, and slider dispatch.

## main3.c

The shared function editor deserializes commands into rows. Temporary text and flag buffers are compiled for gadget, menu, hotkey, and file type actions.

- Major. Cancel restores colors while retaining changes to live shortcut fields. Restore the relevant key and qualifier for each applicable editor. See lines 301–312 and 357–365.
- Major. Clearing the active command text and pressing Okay retains the old command, and explicit Delete leaks the removed string. Apply the same blank-row behavior at commit and free the deleted command once. See lines 503, 1101–1115 and 1351–1368.
- Major. Clipboard Copy compiles the old command list without applying active text. Paste and Clear retain the prior selected row and edit buffer. Commit before Copy, end editing after successful Paste or Clear, and reset the clipboard count when clearing. See lines 216–261 and `main7.c:549`.
- Nit. Swap copies 60 bytes between 100-byte display buffers and refreshes the flags list. Rebuild the swapped display rows from their commands and types. See lines 545–558.
- Nit. The three-byte delay buffer cannot represent all legacy signed byte values. Expand its storage and gadget size and enforce numeric limits at final commit. See lines 1369–1378 and `gadgets.c:258`.

Also reviewed action switching, command serialization, clipboard helpers, and Workbench drop handling.

## main4.c

The drive editor changes individual slots and six-slot banks. Drive slots own their individual path strings.

- Major. Copy Drive and Copy Bank overwrite the destination’s path allocation before staging its replacement. Stage the new paths and release the old allocations only when the full copy can commit. See lines 311–325.
- Major. The directory requester joins the previous file selection to its drawer result, and the drive caller strips the final component to compensate. Use the drawer result directly. Verify paths with and without a final slash. See lines 437–453, `main3.c:1272`, and `library-os4/main/FileRequest.c:194`.
- Nit. Keyboard shortcut capture does not suppress Help, and switching or closing a drive editor can leave Help suppressed after capture. Update Help on each capture transition. See lines 181–186, 383–388, and 588–595.

Also reviewed device enumeration, bank indexing, paint colors, and editor teardown.

## main5.c

File type actions and reusable class definitions follow separate persistence paths. The class editor owns an optional file preview and its byte-selection state.

- Blocker. Class Save truncates the destination on open, ignores some write failures, and can claim success after a short write. An empty list skips writing entirely, and Erase All clears the dirty flag. Stage the output and publish only after successful writes and close. Verify empty saves and preservation of the previous file after an I/O failure. See lines 181–186 and 655–696.
- Major. File type action Cancel restores command pointers while retaining action labels, execution metadata, or class names and recognition edited through nested screens. Work on a complete temporary copy, then commit it on Okay. New actions initialize and copy four of 16 slots and leak temporary strings. See lines 240–260 and 423–462 and `main3.c:379,582`.
- Major. Class Okay serializes the recognition list before applying the active edit. The display array also lacks its final sentinel when full. Apply the active edit before serialization and terminate the list at capacity. See lines 821–827 and 1116–1119.
- Major. Class load and import ignore read results and handle record boundaries differently. The name scanner indexes its output with an input offset on its full-length path, and the recognition editor searches a twelve-entry operation array using a bound of thirteen. Read within the actual input length and handle unknown recognition operations. See lines 532–637, 790–807, and 1270–1330.
- Major. The file preview leaks its buffer on exit and treats alignment padding as actual bytes. Release the preview on exit and derive valid positions from the actual read length. See lines 847, 1120–1130, and 1538–1568.
- Nit. The preview’s mouse Y bound uses `x_off` and the fill rectangle uses `y_off` for its left edge. Use the corresponding axis offsets. See lines 914 and 1517–1523.

Also reviewed file type ordering, class insertion and removal, requester selection mapping, and preview cursor and scrollbar updates.

## Remediation and verification

- `main1.c` now initializes Format for the correct lister, clears operation and system subsection state during menu teardown, synchronizes live hotkeys at rollback and capture transitions, and draws icon previews at their clip bounds.
- `main2.c` stages bank and menu copies, treats self-copy as a no-op, restores row count on Cancel, and sorts by complete menu item names.
- `main3.c` restores shortcuts on Cancel, commits or deletes active rows consistently, clears clipboard state and selection, redraws swapped commands, and validates numeric settings before storing them. The shared delay buffer capacity was updated in `config.h` and `gadgets.c`.
- `main4.c` stages owned paths before replacing them, uses the selected drawer directly, and restores Help when leaving shortcut capture.
- `main5.c` stages class file saves and supports saving an empty list. File type action edits use a complete working copy. Class loading and import share a bounded record reader, active class rows are saved on Okay, the editor bounds-checks recognition operations, and preview positions use the bytes actually read. Preview memory is released on exit.

The five editor translation units compiled with the AmigaOS 4 cross-compiler in a temporary build tree. No AmigaOS GUI runtime checks were run.
