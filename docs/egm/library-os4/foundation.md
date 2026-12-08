# Library startup, build and rendering review

The resident supplies the shared library base and publishes a fixed-order interface. Applications open that interface independently. The rendering helpers share library dependencies, caller-owned RastPorts, and explicit allocations for persistent gadget images.

### `init.c`

The resident allocates only a public Library even though initialization writes the private segment pointer beyond it. Each open also replaces shared dependency pointers, and each close releases the latest set even while other clients remain active. Retain one set of dependencies for the resident's lifetime, unwind partial initialization, and return the segment on delayed expunge. Obtain Exec from the resident initialization argument.

### `dopus_vectors.c`

The generated table is textually included in init.c. Checked vector slots against the public interface, including its reserved slot. Return-type mismatches for the assignment and cleanup functions are fixed in the implementations so the published table stays compatible. The build needs to notice edits to this included source.

### `dopus.library_rev.h`

Holds the library version, revision and resident identification string. Checked numeric and text forms against the resident. No bump is needed for these fixes.

### `Makefile`

The default build uses obsolete STABS and fails on an undeclared legacy string type in several implementation files. Give those files the SDK type spelling, enable compiler dependency tracking, and make the debug build mode deterministic under parallel make.

### `README`

The checked-in generator notes describe empty methods and a required initial revision command. The source has working methods and a checked-in revision header. Update the build guidance to match the library.

### `main/Obtain.c`

The main interface's Obtain method always returns zero. Increment the shared interface reference counter.

### `main/Release.c`

The main interface's Release method always returns zero. Decrement the counter and leave it at zero if a client releases without a reference.

### `main/Do3DBox.c`

Draws the two-tone rectangular border used by several string and button helpers. Traced the pen changes and edge coordinates through its callers. Callers expect the final shading pen, and no independent defect was confirmed.

### `main/Do3DCycleBox.c`

Draws the box and stitches the six-row and two-row cycle artwork into its left edge. Verified both templates against their actual storage and checked drawing mode restoration. The extern declarations should match the read-only bitmap definitions.

### `main/Do3DFrame.c`

Draws a double frame and centers its optional title. The saved pens are narrowed to a char and title placement can extend beyond the frame when localized text does not fit. Preserve full pen values and fit the title to the available frame width.

### `main/Do3DStringBox.c`

Draws nested borders around the string area and leaves the final shading pen for its callers. Checked edge placement against the base box helper. No independent defect was confirmed.

### `main/DoArrow.c`

Clears its rectangle and draws a directional arrow. With tiny or empty geometry the two edge strokes can extend beyond the gadget. Skip empty rectangles and leave only the background when the requested arrow cannot fit.

### `main/DoCycleGadget.c`

Clears the text portion of a cycle gadget and draws a selected label. Negative selections index before the array, and the centering calculation assumes fixed-width glyphs. Guard the selection, fit text within the rectangle, and use the measured width.

### `main/DoGlassImage.c`

Centers the two eight-row glass masks and restores the drawing state. Use declarations matching their read-only storage and preserve the original pen at its native width.

### `main/DrawCheckMark.c`

Uses the seven-row check template and optionally draws with the background pen. Checked the placement, draw-mode restore, and caller behavior for the two states. Read-only storage and full pen width apply here as well.

### `main/DrawRadioButton.c`

Draws the border of an outlined radio button. Checked the edge coordinates with GetButtonImage's origin and raster size. The caller needs to enforce the minimum drawable image dimensions.

### `main/FixSliderBody.c`

Computes knob size for horizontal and vertical controls. The minimum visible body can exceed a short track and a negative track dimension becomes a large unsigned value. Clamp the manual knob size to the track and tolerate an absent render image where the OS draws the knob.

### `main/FixSliderPot.c`

Maps offsets to knob positions. It reads a render image for automatic knobs and converts out-of-range offsets to an unsigned pot. Clamp both the scroll range and the offset before conversion and keep automatic knobs independent of the manual image.

### `main/GetButtonImage.c`

Allocates a planar raster, draws the radio border and positions the image relative to the gadget. Reject dimensions that cannot hold the border or represent the final image and ensure pen values fit the planar bit depth.

### `main/GetCheckImage.c`

Builds an on or off check image in fixed dimensions. Verified the seven rows and the depth calculation for eight-bit pen values. Match the template's actual const declaration.

### `main/GetSliderPos.c`

Converts a proportional pot back to the list offset. The intermediate `(count - lines) + 1` is evaluated in signed int before multiplication. Widen it first and handle an empty or invalid range and absent gadget state.

### `main/SetBusyPointer.c`

Sets the Intuition busy pointer without keeping independent state. Treat a missing window as a no-op and terminate the vararg list directly.

### `main/ShowSlider.c`

Redraws the knob and its uncovered track and restores the original raster state. Manual drawing assumes initialized image storage. Guard the window, property and image pointers, and avoid inverted fill rectangles when a knob spans the track.

## Remediation and verification

- The resident allocates the full private library base. One dependency set stays open until expunge. Failed initialization closes partial state, the final close honors a pending expunge, and the manager and main interfaces maintain reference counts.
- The build uses supported debug information, tracks included files, and rebuilds deterministically when switching between release and debug.
- Slider arithmetic handles empty lists and clamps the offset and manual knob geometry. Automatic sliders accept a missing manual image, and the last pot position maps to the final entry.
- Localized frame titles and cycle gadget labels use measured glyph extents. Templates use matching read-only declarations, pen values retain their full width, and undersized graphics inputs are handled before drawing.
- Host tests using AddressSanitizer and UndefinedBehaviorSanitizer exercised failure to open each dependency or get its interface, two simultaneous clients, delayed expunge, both slider axes, and manual and automatic knobs. LeakSanitizer was unavailable in the host environment. Screen rendering and library loader behavior still need verification on AmigaOS 4.
