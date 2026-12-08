# ConfigOpus runtime review

ConfigOpus runs standalone or exchanges configuration state with Directory Opus through message ports. Its main event loop dispatches section editors, which use snapshots for Cancel. The shared load, save, list requester, and clipboard paths support those editors. The review followed these ownership and persistence boundaries through their callers.

## config-os4/main.c

- **Blocker.** The main Save button exits and reports a saved configuration even when `dosave()` fails or its retry requester is canceled. Have `dosave()` return its result and gate exit on success. Verify a failed save leaves the editor open with its changes available. [main.c](../../../config-os4/main.c#L234)
- **Major.** The Workbench startup branch calls `Forbid()` before looking up the parent port and calls `Permit()` only when that port exists. Balance the pair before standalone fallback. Verify startup with a stale run ID. [main.c](../../../config-os4/main.c#L106)
- **Major.** `getconfig()` stores the parent’s `MainScreen` in `Screen`, which is also used for screens ConfigOpus opens and closes. Cleanup can lower or close a borrowed screen. Track the borrowed screen separately, release public-screen locks and allocated pens on open failure, and close only the screen ConfigOpus owns. Verify shared-screen launch, private-screen fallback, and window-open failure. [main.c](../../../config-os4/main.c#L341) [main.c](../../../config-os4/main.c#L1757) [launchexternal.c](../../../program-os4/src/launchexternal.c#L254)
- **Major.** Undo accepts partial snapshots when an allocation fails, and restoration releases live menus, drives, gadget banks, filetypes, or hotkeys before replacements are ready. `copyconfigonly()` also exposes pointers from the snapshot if either temporary allocation fails. Stage allocations before replacing live state and copy scalar configuration spans around the contiguous embedded menu and drive arrays. Verify Cancel preserves every section when snapshot or restore allocation fails. [main.c](../../../config-os4/main.c#L1023) [main.c](../../../config-os4/main.c#L1132) [main7.c](../../../config-os4/main7.c#L416)
- **Major.** String synchronization passes `sel = -1`, which can leave `hitgad = -1` while processing selected controls. Tick-gadget construction also counts layout directives as gadgets and can publish string gadgets without complete backing storage. Verify string edits preserve selected options and allocation failure leaves no incomplete gadgets attached. [main.c](../../../config-os4/main.c#L645) [main.c](../../../config-os4/main.c#L866) [main.c](../../../config-os4/main.c#L965) [main1.c](../../../config-os4/main1.c#L500)
- **Major.** `getintuimsg()` returns `NULL` after consuming Help or a Save menu event, ending the caller’s drain even when events remain queued. Synthesized Command-S and Command-A skip the shared Save handler. Initialize the raw-key conversion buffer and route synthesized menu events through the same handler. [main.c](../../../config-os4/main.c#L1427)
- **Major.** `open_screen()` dereferences the font result before checking whether both the requested font and fallback failed. Verify the failure exits or falls back cleanly. [main.c](../../../config-os4/main.c#L1606)

## config-os4/main7.c

- **Major.** Menu import compresses titled menus into requester rows, then uses row positions as physical menu slots. A valid configuration with gaps can import the wrong title and commands. Keep source indices beside row labels and verify sparse menus and destination capacity. [main7.c](../../../config-os4/main7.c#L225)
- **Major.** Load clears dirty flags before validating the file, resets them when an import is canceled, and leaks the temporary configuration when retrying. Apply changes and flags at the commit point, clean up each attempt, and preserve the original save destination until Save As succeeds. Verify failed open, rejected retry, canceled import, and subsequent Save. [main7.c](../../../config-os4/main7.c#L67) [main7.c](../../../config-os4/main7.c#L141) [main7.c](../../../config-os4/main7.c#L398)
- **Major.** The Paste requester passes its enumeration counter as the selected index. Pressing Okay before selecting a row can reuse the stale counter. Maintain an independent selection and validate it before accessing the list. The immediate single-selection branch also removes `cmdlist` instead of `listlist`, although current callers use leave-selection or multi-selection mode. [main7.c](../../../config-os4/main7.c#L528) [main7.c](../../../config-os4/main7.c#L576)

## config-os4/main8.c

- **Blocker.** Startup positions 12 Format gadgets using gadget and coordinate arrays of 11 entries. Derive the bound from the declared array and verify both arrays remain aligned. [main8.c](../../../config-os4/main8.c#L426) [gadgets.c](../../../config-os4/gadgets.c#L406)
- **Major.** Toggling out of Swap after selecting its first row dereferences the `ListViewIDCMP()` sentinel. The menu path also resets mode without clearing the first swap selection, and Duplicate can leave its button highlighted after leaving the mode. Reset state by updating the actual hotkey view and active gadget together. Verify switching out of Swap, merging, and entering Duplicate. [main8.c](../../../config-os4/main8.c#L53) [main8.c](../../../config-os4/main8.c#L87) [main8.c](../../../config-os4/main8.c#L201)

## config-os4/main9.c

- **Blocker.** Localization initializes 98 command entries and a sentinel in an array declared for 95 pointers. Use one command count across the IDs, array, and initialization. Verify the actual last command and sentinel. [main9.c](../../../config-os4/main9.c#L534) [data.c](../../../config-os4/data.c#L131)
- **Major.** Clipboard reload keeps the serialized `next` value in the final live node, and save replaces live function pointers with lengths. Header I/O checks also compare signed DOS results with unsigned `sizeof`. Preserve the legacy disk layout using a separate record, terminate each loaded node, and check complete transfers. The editor’s Clear command also needs to reset `clipcount`. Verify a multiple-clip restart, clearing and copying again, and an interrupted read or write. [main9.c](../../../config-os4/main9.c#L193) [main3.c](../../../config-os4/main3.c#L256)
- **Major.** Help loading ignores failed or partial reads and advertises the examined size to its parser. Publish only a complete read and fall back to English when the localized file is unavailable. The unused `readfile()` helper also reports success after any read result. [main9.c](../../../config-os4/main9.c#L32) [main9.c](../../../config-os4/main9.c#L253)

Reviewed startup and cleanup, screen and font ownership, message dispatch, snapshot and import lifecycles, requester state, hotkey modes, localization, and clipboard persistence. Findings are based on source and caller inspection. Runtime checks are pending. No source files were edited during the initial review.

## Remediation and verification

| Finding | Disposition |
| --- | --- |
| Save result and exit | The main Save button exits only after a successful save. Save As commits the destination and clears dirty flags after the write succeeds. |
| Workbench startup and screen ownership | The port lookup balances Forbid and Permit. ConfigOpus keeps the borrowed parent screen separate and releases its own pens and locks on failure. |
| Undo completeness | Snapshot creation fails as a unit. Cancel transfers ownership of complete snapshots without allocating replacement storage. The scalar copy excludes the embedded menu and drive arrays. |
| Tick gadget construction and string synchronization | Layout directives do not allocate gadgets. Failed construction releases incomplete gadgets. String-only synchronization preserves the selected options. |
| Event dispatch and font fallback | The event loop continues draining after Help and Save. Raw-key menu shortcuts enter the shared menu handler. Screen creation checks for a usable font. |
| Menu import and configuration load | Menu selection retains its source slot. Whole-configuration loads commit only after the library reports success. Retry and cancel preserve the current configuration and dirty flags. |
| Paste requester | Clipboard enumeration and selection use separate indices. Closing on a selection removes the corresponding list view. |
| Hotkey modes and Format coordinates | Swap state resets through the active list, Duplicate clears its toggle, and a compile-time assertion checks Format gadget and coordinate array lengths. |
| Command list | The initializer and list capacity share the actual command count. |
| Clipboard persistence | The reader ignores disk linkage and appends complete records. The writer emits a separate record without modifying command pointers in memory. Clear resets the clip count in the function editor. |
| Help and file reads | Help publishes only a complete read and falls back to English. The file helper rejects short reads. |

The PowerPC AmigaOS cross-toolchain compiled all four reviewed files without warnings and linked ConfigOpus in a temporary build directory. The working tree passed the whitespace check for these files. Interactive AmigaOS checks are pending.
