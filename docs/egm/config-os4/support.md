# ConfigOpus support and build review

Baseline `1e34b33` with the shared headers and library changes already present in the workspace. The standard build stopped because legacy declarations use an undefined `STR` alias. An isolated diagnostic build using the SDK's `STRPTR` spelling through a compiler override linked and exposed additional bounds warnings.

### `Makefile`

Builds, links and strips ConfigOpus and generates both catalog sources with FlexCat. A clean parallel build can compile sources before the generated header exists. Header edits also fail to trigger recompilation unless declared by hand. The debug flag is set in a sibling target during the build and can race compilation. Replace STABS with supported debug information, declare the generated prerequisite, generate compiler dependencies and set the DEBUG macro before compilation.

### `config.h`

Aggregates SDK headers and declares the editor's shared state. The undefined `STR` affects declarations and casts across the module. Provide the alias at the shared boundary. Its command list declaration has space for 95 entries, while the initializer uses 98 entries plus a sentinel. Give both sides the same capacity and remove duplicate declarations superseded by the typed prototypes.

### `functions.h`

Declares the module's cross-file callable interfaces through config.h. Checked the typed signatures for catalog loading, undo, screen modes, file classes and gadget layout against callers. The missing string alias is addressed in config.h.

### `ConfigOpus_rev.h`

Holds the legacy and current version strings. Both correspond to the numeric major and minor version, and the current tag includes the recorded subrevision. The old two-part tag is still defined for compatibility. No version change was requested.

### `autoinit_layers_base.c`

Opens layers.library automatically. The constructor can borrow an existing global base, but its destructor closes that borrowed reference. Record the reference this initializer owns and close only that reference.

### `autoinit_layers_main.c`

Acquires the layers interface for the font preview. If it runs before the base initializer, its fallback opens a library reference that it never closes. Track the reference and the interface across constructor and destructor. Missing layers support should leave the editor running and use the font preview fallback.

### `chipdata.c`

Contains the dropbox and requester control bitmaps. Counted 504 dropbox words, which matches 42 rows of six words per plane across two planes. Checked the glass and arrow dimensions against their fixed arrays and rendering references. No actionable defect found.

### `data.c`

Defines shared state, layout descriptors, and the command catalog mapping. There are 98 command IDs but the destination list has only 95 slots. Allocate the sentinel as well, and check the mapping's length at compile time. The consumer change is tracked in the runtime review.

### `configstrings_h.sd`

Generates identifiers and the global catalog table declaration. The header has no include guard, so reuse via multiple include paths would define its enumeration twice. Add an include guard directly to the template and verify FlexCat output.

### `strings_c.sd`

Generates the default catalog table and loader. The table is read-only and the loader imports a typed declaration through config.h. Make both properties explicit in the generated definition. The catalog pointers are owned through the shared library's ReadStringFile and FreeStringFile lifecycle.

### `swapmem.c`

Exchanges bytes in fixed-size editor structs and supplies the module's cleared Exec allocation wrapper. Checked the swap sizes at the callers and the allocation flags required by OS4 message and undo data. The wrapper deliberately returns shared, cleared memory. No actionable defect found in the primitives.

## Shared library persistence

### `library-os4/main/ReadConfig.c`

The reader released the destination's dynamic state before accepting the input, loaded embedded legacy bytes into live pointer fields, and returned success for several incomplete record paths. It now parses into an owned temporary configuration, removes serialized pointer values before cleanup can use them, and commits only after reading complete records. Older inline name and drive encodings still use their existing conversion paths. The PowerPC structure sizes and record counts agree with the bundled version-10022 configuration in `extras/DirectoryOpus.CFG`.

### `library-os4/main/SaveConfig.c`

The writer used a placeholder application.library path to determine its return value after writing. It also overwrote the current file before every record and the final close succeeded. It now writes into a private directory on the destination volume, preserves the existing file until the new data is complete, and restores the previous file if promotion fails. If a separate process prevents restoration, the previous file remains inside the temporary directory. Replacing an existing file uses DOS rename semantics and consequently requires permission to rename that file.

### `library-os4/main/extras.c`

Both the string reader and writer serve the configuration format. The writer now checks the terminator write for empty strings and avoids modifying and reading the same size variable in one expression. The reader bounds the input and always terminates successful strings within its 4096-byte output buffer.

## Disposition

- Fixed the ConfigOpus build prerequisites, compiler dependencies, debug flag ordering, and string declarations.
- Fixed the command table capacity and added a compile-time check against the actual number of command IDs.
- Fixed each layers initializer's ownership and made the font preview's interface optional.
- Fixed the generated catalog guard and table declarations in the FlexCat templates.
- The shared PowerPC library compiled and linked with the build's existing legacy `STRPTR` alias supplied through `DEBUG="-g -DSTR=STRPTR"`. Static inspection using actual PowerPC structure sizes found 11 file type records and one gadget bank in the bundled configuration, with every record accounted for. The AmigaOS runtime save, rollback, and legacy migration paths remain to be exercised on target.

### `library-os4/main/FileRequest.c`

The shared requester now passes the actual save and drawer-only modes to ASL. ConfigOpus uses those modes for Save As and directory selection. Startup and font defaults also handle unavailable requester resources and empty inputs.

The class list and clipboard in ConfigOpus share a staged replacement helper. The clipboard loader limits each record to the bytes remaining in the file. The previous clipboard file stays available when a replacement write or close fails.
