# Program OS4 source review

The review covers 57 project C translation units in `program-os4/src/` and the generated catalog source. Each report records its files individually, with shared headers, templates, and the program makefile covered in the support report.

- [Core application, lister and event code](review-core.md)
- [File operations and custom commands](review-operations.md)
- [Archive, viewer, printing, ARexx and task services](review-services.md)
- [Support code, catalog source and compilation inputs](review-support.md)

This was an uninterrupted source-code adaptation of the document-oriented EGM review. Fresh-context reviewers checked the core, operations, and services groups. The support review and cross-file integration were handled in the main session, with an independent zoom-out pass on the support and viewer lifecycle changes. The earlier baseline review files remain alongside these reports.

## Cross-file fixes

- Screen transitions now wait for viewers to exit. Application shutdown stops the progress process before tearing down the screen. The viewer retains its startup arguments until the child exits. Only callers that extracted an archive file dispose of it.
- Partial file writes and failures in recursive operations now propagate to their callers. Overwrite remediation uses a staging path for the file transfer. The core and operations reports describe the retry, rollback and error-reporting cases.
- Viewer searches have per-call result storage. Concurrent viewers own separate gadget state, and input scanning stays within the loaded buffer.
- Catalog strings stay valid until reload or teardown. The shared requester can opt into break-signal cancellation so viewer shutdown can dismiss its dialogs.

## Verification and remaining limits

- All 57 project C sources passed the exact introductory text and sole-include check. The PowerPC AmigaOS 4 build compiled and linked the program and generated catalog source.
- Host AddressSanitizer and UndefinedBehaviorSanitizer checks covered wildcard rename, numeric sort, copy staging with simulated I/O failures, archive member-name validation, viewer row navigation, hex rendering, text wrapping, search boundaries, and command token capacity.
- The changed `dopus.library` also linked in an isolated build with `DEBUG="-g -DSTR=STRPTR"`. This supplies the legacy `STR` alias required by other library sources and selects debug output supported by the installed compiler.
- OS4 target runtime tests require an AmigaOS environment. Requester, Workbench, device, low-memory and filesystem failure scenarios are listed in the individual reports.
- Viewer shutdown forwards cancellation to the updated DOpus_Print module, and the module aborts outstanding printer-device requests before freeing them. Shutdown still waits for the module to release its startup data. A blocked DOS file handler or a requester outside the module’s control can delay that reply.
- Normal Quit reports pending ARexx replies while leaving the application responsive. A handler that has taken a message must return it before Quit can release its reply port.
- DOpusRT removes the script for completed asynchronous commands without an output window and preserves any captured output. A configured asynchronous output window or interrupted output-window wait still lacks a task-completion protocol.
- The AmigaOS 3 build stops in the existing platform stub because it cannot find `Protos.h`. The common source depends on OS4 interfaces.
- Disabled legacy popup and multi-assign UI behavior were reviewed as existing feature gaps.
