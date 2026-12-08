# dopus.library source review

The review covers all 86 tracked files in `library-os4/`. Each report records its files individually, with cross-references to caller changes where a fix depends on the public interface contract.

- [Resident lifecycle, interface vectors, build and rendering](foundation.md)
- [List views, requesters and gadget handling](interface.md)
- [Configuration, catalogs, files and shared helpers](data.md)
- [Memory ownership, strings, raw keys and value gadgets](text.md)

The EGM review was applied to the existing C implementation. Fresh-context reviewers traced the list view, requester, data and text code. The main review handled the resident, build, rendering and cross-file verification.

## Integrated verification

- The PowerPC AmigaOS 4 build compiled and linked the library in release and debug modes with warnings treated as errors and without the legacy string-type override. Switching back to release rebuilt the objects. A subsequent unchanged build did no work.
- The application, ConfigOpus and DOpus_Print compiled and linked in a clean temporary copy. DOpus_Print used the existing SDK string-type override, which is outside the library build.
- The vector-order check matched all 80 public slots, including the reserved slots. The target compiler also checked all 77 implemented method signatures against both the generated declarations and the public interface.
- Host checks covered dependency setup failure and cleanup, concurrent client lifetimes, delayed expunge, slider endpoints, pool allocation and cleanup, bounded string functions, requester text wrapping, multi-file result paths, and configuration save rollback. The configuration save check also confirmed that serialization clears pointer fields without changing the live pointers.
- Interactive AmigaOS 4 behavior remains unverified. Events delivered concurrently with list-view tracking teardown can still interleave with queued messages being restored.
