# Version History

Altair uses `major.minor.build-label` versions (for example
`0.1.01-beta`). Increments apply to the final numeric component while preserving
the prerelease label. Versions are bumped once per completed milestone.

| Version | Milestone | Summary |
|---|---|---|
| `0.1.0` | Pre-foundation baseline | Initial CLI shell: argument parsing, help/version rendering, command registry, structured diagnostics on stderr, exit-code conventions, in-process tests, and executable smoke tests. |
| `0.1.01-beta` | Phase 1 — Project Foundation & Architecture | Portable `io` console boundary; expanded diagnostics with severity, locations, source context, and code-derived exit codes; language source primitives; `build.altair` layout, discovery, identity validation, source collection, manifest loading and SHA-256 fingerprint, and project inspection; host target boundary; structured process command boundary; compiler probing and minimum-version checks; version parsing and comparison; warning-clean check/build/test scripts; architecture, DSL preparation, and audit documentation. |
| `0.1.08-beta` | Phase 2 — `.altair` Language Frontend | Formal `.altair` specification and reference; flat token model and lexer with nested comments, strings/escapes, and decimal numeric literals; `LEX001`-`LEX005` and `PARSE001`-`PARSE009` diagnostics; flat arena AST with source locations and canonical renderer; recovery parser with bounded nesting; unified frontend entry point with stable diagnostic ordering; valid, invalid, and recovery fixtures with token, lexer, AST, parser, and frontend tests; Nirqoba borrow-summary compiler defect recorded with temporary workaround. |
