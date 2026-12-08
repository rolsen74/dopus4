# ConfigOpus screen and gadget review

The initial review was read-only. Source tracing covered the nine files below. It did not include a build or runtime checks.

## Scope and design

`doscreenconfig` runs seven screen settings panels and uses a `ConfigUndo` snapshot for Cancel. The panels share configuration data, gadget declarations, and drawing state. Palette and font previews also affect the live window or screen. Paint Mode uses a separate modal requester.

The review focused on the lifetime of panel data, restoration of configuration and live previews, and platform resource availability. Existing palette, list-view, font, and slider helpers cover the required operations. The serialized configuration layout can stay intact.

## screen.c

- Blocker. The Workbench preset uses the full configured depth for the destination offset in a 16-colour local palette and reads source data through a shallow screen snapshot (659–698). Bound destination and source reads separately, using a locked source screen.
- Major. Cancel restores configuration while live RGB changes and already applied font previews can remain (541–556, 653–704, 1002–1010). Verify restoration after switching panels.
- Major. Screen Mode continues after empty enumeration or failed list allocation, and Fonts can publish incomplete cached lists or let filtered lists overwrite the master list through shared fallback pointers (763–889). Verify entry can be retried after allocation failure.
- Major. Mode selection can display clamped dimensions while retaining the previous values and reconstructs public screen identity from a potentially truncated localized label (603–645). Verify different dimension bounds and long public screen names.
- Major. Colour hit testing compares rectangle index with role, and opening Colours can auto-increment a valid pen beyond the table (150–160, 752–754). Check later duplicate hit areas and matching string pens.
- Nit. The old general-font name holds 30 bytes while the configured name allows 40 (32, 924, 1005). Verify unchanged longer names.

## screen_screenmode.c

- Major. The unconditional depth of eight overwrites the preceding clamp (175–186). Verify opening and leaving the panel with an unchanged lower depth.
- Major. Workbench mode metadata uses unchecked queries or a shallow snapshot (47–57, 92–93). Keep the screen locked during reads and handle unavailable metadata.
- Major. Mode description can return NULL, controls dereference it, and lookup maps a negative index to the first node (158–160, 216, 221, 279–291). Verify empty enumeration and failed selection.
- Nit. Related mode list code duplicates existing strings (screen.c 771–776), and sorting uses a hardcoded pointer size (275).

## screen_fonts.c

- Major. Font preview assumes Layers and a usable clip region. Fallback uses nominal glyph width, and the final row can extend below the preview (153–206). Check actual font extents and resource availability.
- Major. Preview passes the configured name to a loader that can overwrite it. Missing fonts can leave stale selected rows and sizes. The caller can store the negative lookup result, and typed size can exceed the existing storage field (48–111, 163; screen.c 371–375 and 586–588).

## screen_colors.c

- Major. Negative RGB input is converted to unsigned before the clamp and therefore takes the maximum value (54–66).
- Nit. `solidblock` draws to its supplied port but resets the global port's background. Its centering uses a constant eight-pixel glyph width (304–317).

## screen_arrows.c

- Major. One placement in each horizontal and string-gadget preview omits the window offset (102, 157). Unsupported saved placements leave coordinates uninitialized (43–60, 98–115, 153–170). Verify fallbacks and placement with nonzero borders.

## screen_palette.c

- Major through caller. RGB scaling shifts require supported component precision, while palette setup uses an unchecked display data query result (screen.c 728–740). The 4-, 8-, and 16-pen swatch geometry agrees with hit testing.

## screen_sliders.c

The position bits, labels, drawing offsets, and preview placement agree with both lister runtime panes. No independent defect was found.

## paint_mode.c

- Major. A previous multiselect requester can leave the shared gadget chain with All ahead of Cancel (44–51; main7.c 445–458). Verify Paint Mode after closing a multiselect requester.
- Major. Paint preview modifies the caller's remembered colours before confirmation and ignores Enter and Escape events (52–79). Verify cancellation preserves existing colours.

## gadgets.c

- Major. The optional Format Owner and Group fields are unreachable because the chain ends early (429–433). The main8.c position setup also scans 12 entries for arrays of 11. The runtime reviewer owns the companion change.
- Major through caller. A three-byte delay buffer and editable capacity cannot display every value of the existing signed byte (258, 263; main3.c 1432). Coordinate capacity and validation with the editor changes.

## Remediation dispositions

| Finding | Disposition |
| --- | --- |
| Workbench preset bounds and screen lifetime | Fixed in `screen.c`. The source colour map remains locked, and the first and last pen reads each fit the available source and destination ranges. |
| Cancel leaves live preview changes | Fixed in `screen.c`. Cancel tears down the current panel without refreshing provisional settings, restores the configuration, reopens if the active depth or font differs, then restores the captured live RGB values. |
| Partial mode or font initialization | Fixed in `screen.c` and `screen_screenmode.c`. Panel setup propagates allocation failures and releases registered views and owned mode data. Font catalog allocations become visible only after a complete build. |
| Displayed dimensions diverge from saved dimensions | Fixed in `screen.c` and `screen_screenmode.c`. Selecting a mode commits its validated dimensions, including both window dimension mirrors. |
| Public screen identity reconstructed from label | Fixed in the internal `ScreenMode` record. The selected screen uses its copied raw name. Names that cannot fit the existing serialized field are omitted from the picker. |
| Colour role hit testing and automatic string pen mutation | Fixed in `screen.c`. Hit testing uses the role recorded for each rectangle, and opening Colours preserves equal string pen selections. |
| General font comparison truncates long names | Fixed in `screen.c`. Tracking uses the full configured font name capacity and follows the font applied by each editor reopen. |
| Screen mode forces eight bitplanes | Fixed in `screen_screenmode.c`. Browsing keeps the selected depth intact, and selecting a mode applies its depth bounds. Fixed-depth controls are disabled. |
| Workbench metadata and missing mode selection | Fixed in `screen_screenmode.c` and `screen.c`. Metadata queries are checked while their required screen stays locked. Missing selections leave mode controls disabled until a valid row is chosen. |
| Duplicate mode labels and hardcoded pointer size | Fixed in `screen.c` and `screen_screenmode.c`. List rows use their owned mode label, and swapping uses the actual offset of the first data field. |
| Font preview resource and drawing bounds | Fixed in `screen_fonts.c`. Layers and region creation are checked. When clipping is unavailable, sample rows are measured and drawn only if they fit within the preview. |
| Font fallback mutates configuration or leaves stale selection | Fixed in `screen_fonts.c` and `screen.c`. Preview uses a local copy, list selection is rebuilt for the active role, and persisted sizes must fit the existing one-byte field. |
| Negative RGB value clamps to maximum | Fixed in `screen_colors.c`. The signed value is clamped before conversion. |
| Swatch drawing uses global port or hardcoded character width | Fixed in `screen_colors.c`. Swatch drawing resets the supplied port and measures the label with its active font. |
| Arrow previews ignore border position or unknown positions | Fixed in `screen_arrows.c`. The window offset is applied to both horizontal drawings and invalid placements use the first position. |
| Palette component precision unchecked | Fixed at palette panel entry in `screen.c`. The default precision is used when display metadata is unavailable or outside the supported range. |
| Slider placement | Source comparison found no independent defect in `screen_sliders.c`. |
| Paint Mode loses Cancel, changes remembered colours during preview, or drops keyboard input | Fixed in `paint_mode.c`. The requester owns its two-button chain, stages edits, and handles Enter and Escape. |
| Format gadget chain and delay capacity | Fixed in `gadgets.c` and coordinated with the runtime and editor changes. The Format chain reaches the optional fields, and delay text can represent the existing signed byte. |

The PowerPC AmigaOS cross-compiler compiled all nine assigned translation units in a temporary tree with no diagnostics. `git diff --check` passed. The integrated build and runtime verification are tracked by the parent review. The normal AmigaOS UI scenarios above were checked by source tracing and have not been run interactively.
