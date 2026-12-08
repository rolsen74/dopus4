# OS4 library interface review

Reviewed the current working tree at baseline `1e34b33`. The library translates Directory Opus layout descriptors into Intuition windows, menus and gadgets. ConfigOpus uses the list and menu helpers, and both applications use the requester helpers. Findings derive from source inspection, call sites and the local AmigaOS SDK headers. Behavioral verification on AmigaOS remains a separate step.

### `AddListView.c`

- Major. Checkbox layout recalculates the text column count after the 128-column cap. The renderer copies that many bytes to a 128-byte row buffer. Keep the final count within the renderer bounds and validate the list and slider geometry before attaching gadgets. [AddListView.c](../../../library-os4/main/AddListView.c#L105) · [DisplayView](../../../library-os4/main/extras.c#L343)
- Nit. The default slider background branch overwrites the foreground pen. Assign the background pen and calculate the final row and column edges consistently with hit-test comparisons. [AddListView.c](../../../library-os4/main/AddListView.c#L87)

### `ListViewIDCMP.c`

- Major. The wheel branch reads the message payload after replying, then scrolls whichever list begins the chain. Resolve the matching active list in the message's window and read the payload before replying. Preserve the existing return convention for messages the caller still owns. [ListViewIDCMP.c](../../../library-os4/main/ListViewIDCMP.c#L189)
- Major. Modal mouse tracking drains and replies to unrelated window messages, including close and keyboard events. The slider loop also accepts releases for other controls, and the window flags snapshot comes from the head of the chain. Match the gesture to its originating window and gadget, and preserve unrelated messages for the caller. [ListViewIDCMP.c](../../../library-os4/main/ListViewIDCMP.c#L75)

### `RefreshListView.c`

- Major. A list growing without a supplied selection table retains the original internal allocation. A list with a supplied table allocates a replacement on every refresh, retains each old block until removal and publishes a null pointer on failure. Stage the new count and selection together, preserve the overlapping selections when no source table is supplied, clear new entries and free the prior block after commit. [RefreshListView.c](../../../library-os4/main/RefreshListView.c#L63)
- Major. The renderer consults the supplied selection table for blank rows after the last item. Bound that access by the item count in the shared list renderer. [DisplayView](../../../library-os4/main/extras.c#L397)

### `RemoveListView.c`

- Major. Removal frees the allocation pool but leaves `gadadd` and gadget pointers intact, so repeating the call attempts to remove a freed gadget chain. Clear the internal attached state and pointers after releasing the pool. Check add, remove, repeated remove and re-add. [RemoveListView.c](../../../library-os4/main/RemoveListView.c#L58)

### `AddRequesterObject.c`

- Major. The object enters the requester list before its gadget allocations and text copy finish. An allocation failure can publish an incomplete string gadget or a text object with a null label. Link the object only after its required allocations succeed. [AddRequesterObject.c](../../../library-os4/main/AddRequesterObject.c#L116)
- Major. The custom tag scanner ignores `TAG_SKIP` and follows a null `TAG_MORE` target. Use Intuition's companion Utility tag iterator, preserve the existing order of requester layout tags and reject unsupported object types. The public header declares `GADGET_GLASS`, which currently reaches the end of the gadget switch with type zero. [AddRequesterObject.c](../../../library-os4/main/AddRequesterObject.c#L97) · [Requester API](../../../include-os4/dopus/requesters.h#L199)

### `RefreshRequesterObject.c`

- Major. A text object with no label goes directly through `ObjectText`, whose loop dereferences it. Keep optional labels safe and ensure an allocation failure cannot leave a partial object in the refresh chain. [RefreshRequesterObject.c](../../../library-os4/main/RefreshRequesterObject.c#L74) · [ObjectText.c](../../../library-os4/main/ObjectText.c#L82)

### `OpenDORequester.c`

- Major. The default public-screen path uses an uninitialized screen snapshot when the lock in `GetWBScreen` fails. Lock the actual default public screen through setup and release it on each exit. Open a fallback font into local ownership, publish it only on success, and clean it up with the window if requester setup fails. Compute dimensions in a wide type and validate before assigning to legacy window fields. [OpenDORequester.c](../../../library-os4/main/OpenDORequester.c#L69) · [GetWBScreen.c](../../../library-os4/main/GetWBScreen.c#L57)

### `CloseRequester.c`

- Major. Closing a fallback font leaves its pointer and ownership bit set. Program requesters reuse a static base and assign their borrowed font before their next open. A stale ownership bit makes the later close release the borrowed font. Clear the owned fallback, object head and private allocation pointer during teardown and clear the borrowed string extension's font only if it still references the released font. [CloseRequester.c](../../../library-os4/main/CloseRequester.c#L58) · [Requester setup](../../../program-os4/src/main8.c#L631)

### `DoSimpleRequest.c`

- Major. Empty text reads before the allocated buffer. Keyboard lookup falls through to read `rets` or `keys` past their final element when no button matches. Buttonless requests also fall into those lookups. Test search bounds before indexing and route recognized keys through an initialized visible gadget. Construct the optional string control independently of button count and preserve the cancel return and caller buffer behavior. [DoSimpleRequest.c](../../../library-os4/main/DoSimpleRequest.c#L197) · [Keyboard dispatch](../../../library-os4/main/DoSimpleRequest.c#L633)
- Major. With no parent the routine uses Intuition's unretained first screen, then immediately dereferences it. Use a held default public screen through window opening. Keep the existing break-signal behavior and release resources from each setup failure. [DoSimpleRequest.c](../../../library-os4/main/DoSimpleRequest.c#L104)

### `ObjectText.c`

- Major. Null text is dereferenced. Guard the input and measure the rendered text with `TextLength` so positioning works with proportional fonts. The current bounded copy and first-underscore shortcut behavior can be retained. [ObjectText.c](../../../library-os4/main/ObjectText.c#L65)

### `DoRMBGadget.c`

- Major. A temporary gadget receives only a partial field initialization before being handed to Intuition. Restore only the report-mouse bit owned by the routine, since restoring all the captured window flags can overwrite changes made while tracking. Determine release selection from the release coordinates. [DoRMBGadget.c](../../../library-os4/main/DoRMBGadget.c#L91)

### `AddGadgets.c`

- Major. The label parser writes unbounded text into an 80-byte array and measures the original label, so underscore removal also miscenters proportional text. Reuse the bounded shared underscore parser and measure the exact displayed characters. Keep the gadget count sent to Intuition separate from the label index when empty label entries are skipped. [AddGadgets.c](../../../library-os4/main/AddGadgets.c#L112)

### `AddGadgetBorders.c`

- Major. The code replaces render pointers with borders while leaving the image-render flag in place, and it combines highlight modes as if they were independent bits. Preserve image-backed gadgets and replace the highlight mode through the Intuition mode mask for compatible border-backed gadgets. [AddGadgetBorders.c](../../../library-os4/main/AddGadgetBorders.c#L61)

### `CreateGadgetBorders.c`

- Major. Failure to allocate the unselected border leaves the output pointing at an allocated but uninitialized selected border. Only publish both fully configured outputs after successful allocation and clear or free partial allocations on failure. [CreateGadgetBorders.c](../../../library-os4/main/CreateGadgetBorders.c#L67)

### `DisableGadget.c`

Sets the disabled bit and paints the complementary ghost overlay once. Reviewed the transition together with the paired enable path. The graphics state issue is in `GhostGadget.c`. [DisableGadget.c](../../../library-os4/main/DisableGadget.c#L60)

### `EnableGadget.c`

Clears the disabled bit and applies the same overlay to reverse it. Reviewed the transition with the ConfigOpus screen-mode and editor call sites. The graphics state issue is in `GhostGadget.c`. [EnableGadget.c](../../../library-os4/main/EnableGadget.c#L60)

### `GhostGadget.c`

- Nit. The overlay discards the caller's fill pattern and can send inverted coordinates to graphics when insets consume the control. Preserve the previous pattern and skip an empty or inverted rectangle. [GhostGadget.c](../../../library-os4/main/GhostGadget.c#L62)

### `HiliteGad.c`

- Nit. The complement overlay inherits the caller's fill pattern and can send inverted coordinates to graphics for an empty gadget. Use a solid highlight and restore the caller's raster state. [HiliteGad.c](../../../library-os4/main/HiliteGad.c#L58)

### `SelectGadget.c`

Flashes a selected and unselected border pair or toggles a complement overlay twice. Reviewed the image flag test and draw-mode restoration. The associated border and raster-state findings are in `AddGadgetBorders.c` and `HiliteGad.c`. [SelectGadget.c](../../../library-os4/main/SelectGadget.c#L60)

### `FSSetMenuStrip.c`

- Nit. This routine lays out the classic menu strip before installing it. A chained text item's reported height covers only its first run, while other runs advance the next item's position. Image items never receive a height. Set each item's height from its rendered content and preserve ConfigOpus's top-level spacing and separator behavior. The checked ConfigOpus menus use single-run text labels and image separators. [FSSetMenuStrip.c](../../../library-os4/main/FSSetMenuStrip.c#L110) · [ConfigOpus menu definitions](../../../config-os4/data.c#L236)

## Remediation verification

- List views now clamp checkbox text width, refresh selection storage when the item count grows, and clear the attached gadget state on removal. List event dispatch reads wheel data while it owns the message and checks the target window and pointer coordinates. Pointer gestures preserve unrelated messages and terminate on window deactivation or closure. Restoration returns already queued messages in order behind the deferred ones. Exec provides no atomic prepend operation for a message port, so an event posted during restoration can still interleave.
- Requesters now hold the public-screen reference through window opening, release an owned fallback font exactly once, and publish requester objects after initialization. The simple requester uses one line-splitting routine for measurement and drawing, handles absent or unmatched buttons, and initializes file-request data in both directory and file modes.
- Gadget rendering bounds label parsing, commits border pairs together, preserves image render types and restores the caller's fill pattern. Classic menu items now derive measured height from their text runs or images.
- All 20 source files in this review cross-compiled with the AmigaOS SDK using optimized warnings-as-errors builds. The working tree passed `git diff --check`. The AmigaOS GUI paths still require runtime exercise.
