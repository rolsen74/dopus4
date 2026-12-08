# Allocation, string, keyboard, and gadget helpers

The review covers 22 exported helpers in `library-os4/main/`. The public interface fixes their argument types and return values. Repository call sites clarify which buffers contain a character, a complete C string, or a string gadget value. Findings come from source and SDK header inspection. The remediation section records build and runtime verification.

## LAllocRemember.c

- Major. Adding the size header to the requested `ULONG` can wrap before allocation. Reject requests whose size cannot be represented together with the header. Check the bound before creating or modifying a remember key. See lines 65–92.
- Major. The first allocation fixes the pool's flags for every later request. The bitmap helper allocates its image and `MEMF_CHIP` plane data with one key, so its plane allocation does not get the requested flags. Manage pool selection and free operations together, with the originating pool recorded for each entry. Verify mixed allocation requests in both orders. See lines 70–92 and `extras.c` in `get_image_data`.

## LFreeRemember.c

- Major. Bulk release destroys only the `fast` pool, despite the shared design having a `chip` member. The current allocator never fills the second member, so this is a coordinated fix for honoring allocation flags. Destroy every pool owned by the key before freeing and clearing it. See lines 56–72.

## LFreeRemEntry.c

- Major. Single-entry release infers pool ownership from memory type. The allocator stores every entry under `fast`, so a chip allocation routed to `chip` at release is skipped. Use the actual originating pool under the supplied key. Verify individual release followed by bulk release for mixed allocations. See lines 63–82 and `LAllocRemember.c:80–92`.

## LStrCat.c

- Major. The exported unbounded concatenate inherits the empty-source error in `LStrnCat`. Its hardcoded source limit also silently truncates a sufficiently long input. Implement complete concatenation under this compatibility entry point's caller-supplied storage contract. See lines 57–60.

## LStrCmp.c

- Major. The wrapper inherits the narrowed signed difference in `LStrnCmp` and declares longer strings equal when they match through an arbitrary cutoff. Keep the three-way result and compare through the first unequal byte or terminator. See lines 57–60.

## LStrCmpI.c

- Major. The wrapper inherits the narrowed comparison in `LStrnCmpI` and declares strings equal when they match through the cutoff. Compare complete strings using the same case folding as the bounded counterpart. See lines 57–60.

## LStrCpy.c

Copies through the source terminator. The fixed signature assumes a valid string and sufficient destination storage. No independent correctness issue was found for that contract. See lines 57–60.

## LStrnCat.c

- Major. The loop copies a byte before testing for the source terminator and then checks the following byte. With an empty source this reads beyond the string and can write beyond the destination needed for the unchanged result. A negative count also starts the copy. Stop at a nonpositive count or the current source terminator and write one terminator. The count limits appended bytes. See lines 58–67.

## LStrnCmp.c

- Major. The bounded comparison reads before checking its count, and narrowing the difference to `int8` can reverse its sign. Compare unsigned bytes with a wider result and check the remaining count before reading each byte. There are no direct in-tree callers outside the wrapper. Verify three-way ordering, zero and negative counts, and equality when a mismatch follows the comparison range. See lines 58–77.

## LStrnCmpI.c

- Major. The same count and signed difference defects affect case-insensitive comparison. Preserve Utility case folding, compare its outputs as unsigned bytes, and check the count before reading. Verify that case differences alone compare equal within the range. See lines 59–79.

## LStrnCpy.c

- Major. The loop reads one more byte than its output will retain. The final decrement also writes before the destination when `len` is negative. Keep `len` as the maximum payload count and write the terminator after the copied prefix. Treat a negative count as a no-op and allow zero to produce an empty string. See lines 58–69.

## StrCombine.c

- Major. The call passes the intended payload length as the `strlcpy` capacity, losing one character before appending the second source. A nonpositive capacity can lead to invalid indexing and an invalid copy capacity. For a positive capacity, copy the first source using the full destination capacity and append the second through the same capacity. Preserve the integer length result and define it for zero capacity before touching storage. Verify empty prefix, exact fit, and truncation in either source. See lines 60–71.

## StrConcat.c

- Nit. The signed capacity converts to `size_t` before the library call, and the attempted length narrows back to `int` before the fit check. Return false for nonpositive capacities before accessing storage and compare the size-typed result with the validated capacity. Preserve true on exact fit including the terminator. See lines 59–67.

## StrToLower.c

Copies through the case-folded terminator and uses a null source to clear the destination. The destination must be writable and large enough, and exact in-place conversion is supported. No independent correctness issue was found. See lines 58–69.

## StrToUpper.c

Uses Utility case folding and supports exact in-place conversion, which the class editor relies on. The destination must be writable and large enough. A null source clears the destination. No independent correctness issue was found. See lines 58–69 and `config-os4/main5.c:1515`.

## TackOn.c

- Major. The path length scan ignores the supplied destination capacity, and a negative length converts to a large unsigned capacity on append. Reject nonpositive capacities before scanning, bound the initial scan, and keep the result as the actual stored length for valid inputs. Preserve volume-colon and directory-slash handling and allow a null filename to request only a trailing separator. Verify full buffers and empty paths. See lines 59–68 and `program-os4/src/main2.c:399`.

## RawkeyToStr.c

- Major. Qualifier-only formatting subtracts the separator length even when the separator was truncated or absent. The display-buffer initialization also writes with zero capacity. Build modifier labels so separators appear between components, and honor the display buffer's capacity. The raw-character output is independent of that capacity, as the lister requests it with a null display buffer and zero capacity. See lines 76–79 and 173–197 and `program-os4/src/doidcmp.c:917`.
- Major. The console device stays open when interface acquisition fails, and the acquired interface is never dropped on success. Release the interface before closing the device, then release the I/O request. Close the device on interface failure too. See lines 142–166.
- Major. Some successful conversions and all early failures leave the requested raw character unchanged. Initialize it before conversion, and copy a character only when `RawKeyConvert` reports output. Preserve its single-byte contract. The lister and capture dialogs read that byte without checking the return status. See lines 76–85 and 131–169 and `config-os4/main3.c:310`.

## CheckHexGad.c

- Major. The parse result is ignored and the parsed value is narrowed to signed before comparing with the permitted bounds. Text normalization also bypasses refresh when the numeric value is unchanged. Check for invalid and out-of-range values before narrowing, format as unsigned hexadecimal, and refresh after any text change. Retain the existing numeric correction signal and the explicit empty-input fallback. See lines 62–90 and `config-os4/main.c:1092`.

## CheckNumGad.c

- Major. Unchecked `atoi` cannot distinguish invalid text from zero and leaves out-of-range conversion undefined. Replacing the gadget text also bypasses refresh when the numeric value remains the same. Use checked conversion with range handling, independently detect a formatting change, and keep the return value meaningful to callers that beep or restore focus on correction. See lines 65–84 and `dopus_print-os4/printreq.c:1031`.

## ActivateStrGad.c

Skips disabled gadgets, sets the cursor position from the justification mode, refreshes the gadget, and activates it. The call expects a string gadget in a valid window. No independent correctness issue was found. See lines 58–71.

## RefreshStrGad.c

- Major. `GFLG_GADGHNONE` occupies the full highlight field. Clearing that mask after refresh permanently changes gadgets configured with box, image, or no highlighting to complement mode. Save and restore the original highlight bits around refresh. Verify each highlight mode and preservation of other flags. See lines 58–64 and the identical sequence in `program-os4/src/main2.c:403–406`.

## UScoreText.c

- Nit. A glyph with zero advance produces a backward underline because the endpoint always subtracts one. Draw the underline only for positive measured width and preserve the cursor recorded after drawing the text. See lines 68–78.

## Remediation and verification

- `LAllocRemember.c`, `LFreeRemember.c`, and `LFreeRemEntry.c` now share a private pool representation. Allocation checks the padded size and opens a pool for each distinct set of flags. New pools join the key only after a successful allocation. An entry records its originating pool for individual release, and bulk release frees every pool under the key.
- `LStrCat.c` concatenates the complete source. `LStrnCat.c` stops at the current source terminator or the supplied count. `LStrnCpy.c` copies up to its payload count, terminates the destination, and treats a negative count as a no-op.
- `LStrCmp.c`, `LStrCmpI.c`, `LStrnCmp.c`, and `LStrnCmpI.c` preserve the three-way result using standard or Utility string comparisons. Bounded comparisons use the count before reading data. Case-insensitive comparisons use AmigaOS Utility collation. [AmigaOS Utility string functions](https://wiki.amigaos.net/wiki/String_Functions)
- `StrCombine.c` uses the full destination capacity for both operations and returns the attempted length of its append, with zero returned for a nonpositive capacity. `StrConcat.c` checks signed capacity before appending and tests fit with the native size type.
- `TackOn.c` bounds its initial path scan and terminates an already full path at the last available byte. Valid paths keep the volume-colon and directory-slash rules and return their stored length.
- `RawkeyToStr.c` bounds formatting and inserts separators between components. It initializes the independent raw-character byte before any early return. The console conversion owns its reply port and releases the interface, device, I/O request, and port in that order where acquired.
- `CheckNumGad.c` and `CheckHexGad.c` check conversion and clamping separately from display normalization. They refresh for a changed string, report invalid or clamped input, and keep the original string if the corrected text cannot fit the gadget buffer.
- `RefreshStrGad.c` restores the highlight mode after refreshing. `UScoreText.c` draws an underline only for positive measured width and bounds the text length to the graphics API count. `ActivateStrGad.c` uses the SDK's existing `StringInfo.Buffer` type directly.

All 22 translation units cross-compiled in a temporary tree with the AmigaOS 4 GCC toolchain. Warnings were treated as errors, with unused interface arguments excluded. The object files combined successfully with a relocatable link. AmigaOS runtime checks remain pending.

The new private `remember_pool.h` records each allocation's originating pool, without changing the public remember key declaration. Host checks covered distinct memory flags, individual release, bulk release, and cleanup when an allocation for a new pool failed.
