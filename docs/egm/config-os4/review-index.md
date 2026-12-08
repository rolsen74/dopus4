# ConfigOpus source review

The review covers all 29 tracked files in `config-os4/`. Each report records individual files. It also covers the shared `dopus.library` configuration reader and writer where their behavior determines whether ConfigOpus can reliably load and save.

- [Main window, load and save, hotkeys, and clipboard](runtime.md)
- [Operation, gadget, menu, function, drive, and file type editors](editors.md)
- [Screen, palette, font, and paint panels](screen.md)
- [Build inputs, shared declarations, and configuration persistence](support.md)

The EGM design review was applied to existing C source. Fresh-context reviewers traced the runtime, settings editors and screen panels. The main review covered support files and cross-file integration. At baseline the installed cross-compiler needed a manual string-type override to build ConfigOpus. An isolated diagnostic build exposed array-bound and write-handling problems that corroborated the source findings.

## Integrated verification

- All 29 tracked files have individual review entries. The generated source and header were recreated from their reviewed FlexCat templates during the clean build.
- The AmigaOS 4 cross-compiler built and linked ConfigOpus in release and debug modes with warnings treated as errors. Switching back to release rebuilt all 24 translation units. A subsequent unchanged build did no work.
- The updated shared library built and linked separately. A host test using AddressSanitizer and UndefinedBehaviorSanitizer exercised normal configuration saves, I/O failures at write and close, promotion rollback, and a complete configuration string transfer. Leak detection was unavailable in the test environment.
- A static format check walked the bundled configuration using structure sizes emitted by the PowerPC compiler. It accounted for 11 file types and one gadget bank across the full file.
- Interactive requester behavior, preview and screen restoration, and real filesystem rollback on AmigaOS 4 remain unverified. Earlier format versions were handled in the reader but only the bundled current-format configuration was available for the static file check.
