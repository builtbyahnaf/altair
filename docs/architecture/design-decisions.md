# Design Decisions

This document records decisions made during Phase 1 and the reasoning behind
them. Each entry is a durable constraint unless superseded explicitly.

## D-001: Nirqoba-only product implementation

**Decision:** Altair's implementation is Nirqoba. External compilers and tools
are invoked as processes; operating-system calls are confined to explicit
platform boundaries.

**Reason:** Altair is the build infrastructure companion for Nirqoba. Switching
implementation language for convenience would violate the project's core rule
and fragment maintenance.

## D-002: Manifest is `build.altair`, not TOML

**Decision:** The project manifest filename is `build.altair` in the `.altair`
DSL. `Nirqoba.toml` remains only the Nirqoba compiler's own build manifest for
building Altair itself.

**Reason:** Altair is intended to have one declarative DSL for project
configuration and build descriptions. A TOML manifest would split configuration
across two formats and contradict the DSL direction. The filename is centralized
in `src/core/config.nrqba` and `src/project/layout.nrqba`.

**Status:** Filename and layout implemented; grammar formalized in Phase 2.

## D-003: No Win32 FFI for standard streams

**Decision:** `src/platform/console.nrqba` delegates to Nirqoba 1.1's portable
`io.write_stdout` and `io.write_stderr` rather than calling Win32 directly.

**Reason:** The earlier Win32 FFI implementation was a temporary boundary for a
missing standard-library capability. Nirqoba 1.1 ships `io`, so the FFI was
removed while keeping the `console` interface unchanged.

## D-004: Process execution goes through one boundary

**Decision:** All external process execution goes through
`src/platform/command.nrqba`, which takes a program and an explicit argument
vector, captures stdout and stderr separately, and returns `CommandResult` or a
structured `CommandError`.

**Reason:** No shell strings, consistent error mapping, and one place to adapt
when the underlying process API changes. `src/toolchain/compiler.nrqba` uses
this boundary rather than `process` directly.

## D-005: Command identity is copied into invocations

**Decision:** `Invocation` carries `CommandId` (a flat value) rather than a
borrowed `CommandInfo` reference.

**Reason:** Parsed invocations must be freely storable and passable without
borrow escape or owned-struct copy aliasing. Static command metadata remains in
the registry and is looked up by `CommandId`.

## D-006: Diagnostics own their text and render through a borrow

**Decision:** `Diagnostic` owns its message, file, and hint strings. Rendering
takes `borrow ptr Diagnostic`, so the same diagnostic can be rendered
repeatedly without copying.

**Reason:** Diagnostics are produced in many layers and need stable ownership;
borrowed rendering avoids unnecessary copies while keeping the value reusable.

## D-007: Exit codes derive from diagnostic codes

**Decision:** `exit_code_of(code)` in `src/core/diagnostic.nrqba` maps
diagnostic codes to exit codes. CLI usage codes map to 2, not-implemented to 3,
and unknown codes to 70.

**Reason:** Exit-code behavior stays consistent across parser, dispatch, and
future subsystems and cannot silently report success for an unknown failure.

## D-008: Unsupported commands fail explicitly

**Decision:** Registered but unimplemented commands report `CLI010` on stderr
and exit with code 3. They never print success output.

**Reason:** Placeholder success responses are prohibited. The command surface
can be advertised without pretending capability exists.

## D-009: Nirqoba unqualified imports

**Decision:** Modules import stdlib symbols unqualified and use qualification
only to resolve a real name collision (for example `path.join` when `string` and
`path` are both imported).

**Reason:** Follows the canonical Nirqoba 1.1 style and keeps the warning-clean
check meaningful (`nirqoba check --warnings=all --warning-confirm=never`).

## D-010: Version parsing is numeric, not lexical

**Decision:** `src/core/version.nrqba` parses versions into numeric components
and compares them numerically; missing patch components default to zero and
optional `-label` suffixes are preserved for display.

**Reason:** Lexical comparison orders `0.1.10` before `0.1.2` and cannot compare
compiler versions against minimum requirements reliably.

## D-011: Host target fact is declared behind an interface

**Decision:** `src/platform/host.nrqba` is the single place that names the
verified target triple `x86_64-pc-windows-msvc`.

**Reason:** Nirqoba 1.1 exposes no compile-time target query to user code.
Centralizing the declaration avoids scattering platform assumptions and limits
the change when a target query becomes available or additional hosts are
verified.

## D-012: Manifest fingerprinting is grammar-agnostic

**Decision:** `src/project/manifest.nrqba` loads raw manifest text and computes
SHA-256 over its exact bytes without interpreting the DSL.

**Reason:** Build and cache subsystems need a reproducible identity for manifest
state independent of parser representation. Parsing is added separately in
Phase 2 and does not replace the fingerprint.

## D-013: Lexical path normalization is not existence validation

**Decision:** Layout and path helpers are pure lexical operations. Filesystem
existence checks are performed only by operations that need them (`discovery`,
`load`, `sources`).

**Reason:** A normalized path need not exist; conflating the two leads to
incorrect rejection of paths and accidental working-directory dependence.

## D-014: No working-directory assumptions in project code

**Decision:** Project operations take an explicit start/root path. They never
fall back to the process working directory implicitly.

**Reason:** Build behavior must be reproducible regardless of where the CLI is
invoked from. The caller resolves the working directory once at the CLI
boundary.
