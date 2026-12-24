# Version History

Altair uses `major.minor.build-label` versions (for example
`0.1.01-beta`). Increments apply to the final numeric component while preserving
the prerelease label. Versions are bumped once per completed milestone.

| Version | Milestone | Summary |
|---|---|---|
| `0.1.0` | Pre-foundation baseline | Initial CLI shell: argument parsing, help/version rendering, command registry, structured diagnostics on stderr, exit-code conventions, in-process tests, and executable smoke tests. |
| `0.1.01-beta` | Phase 1 — Project Foundation & Architecture | Portable `io` console boundary; expanded diagnostics with severity, locations, source context, and code-derived exit codes; language source primitives; `build.altair` layout, discovery, identity validation, source collection, manifest loading and SHA-256 fingerprint, and project inspection; host target boundary; structured process command boundary; compiler probing and minimum-version checks; version parsing and comparison; warning-clean check/build/test scripts; architecture, DSL preparation, and audit documentation. |
