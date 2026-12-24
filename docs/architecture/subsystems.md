# Subsystems

This document defines the responsibility and boundary of each Altair subsystem.
Planned subsystems are listed with their intended interfaces so later phases
have a target, but only implemented modules are marked as such.

## Implemented subsystems

### Core (`src/core/`)

| Module | Responsibility |
|---|---|
| `config` | Program name, version, tagline, and default manifest filename. Single source of truth for CLI identity. |
| `command` | Command registry (`CommandId`, `CommandInfo`). Shared by parser, help rendering, and dispatch. |
| `diagnostic` | Diagnostic model: severity, stable code, message, optional file/line/column, hint. Rendering, source-context caret, and code-to-exit-code mapping. |
| `exit_code` | Exit-code constants and human-readable descriptions. |
| `version` | Version parsing (`major.minor[.patch][-label]`), numeric comparison, and formatting. |

### Language (`src/language/`)

| Module | Responsibility |
|---|---|
| `source` | Source positions, line/column computation, line extraction, `.altair` path classification. |
| `source_file` | Loads an `.altair` file through the filesystem contract and exposes location helpers over the loaded text. |
| `token` | Flat token kinds, token payload fields, constructors, and token description helpers. |
| `frontend_diagnostics` | Stable `LEX*` and `PARSE*` codes and the located frontend error constructor. |
| `lexer` | Single-pass lexer producing tokens, byte-based locations, and lexical diagnostics. |
| `ast` | Flat arena AST for declarations, values, arrays, and source locations. |
| `ast_render` | Deterministic canonical `.altair` rendering of an AST document. |
| `parser` | Recursive-descent parser with bounded nesting and error recovery. |
| `frontend` | Unified lex-and-parse entry point returning the AST and ordered diagnostics, including file loading. |

The Phase 2 language layer performs lexical and syntactic analysis only. It
never validates project semantics, interprets paths, or executes behavior. The
semantic analyzer belongs to Phase 3 and will consume the AST and diagnostics.

### Project (`src/project/`)

| Module | Responsibility |
|---|---|
| `layout` | Canonical names (`build.altair`, `src/`, `tests/`, `build/`) and pure lexical path helpers. |
| `discovery` | Searches upward from a start directory for a directory containing `build.altair`. |
| `identity` | Project-name validation rules. |
| `sources` | Deterministic collection of `.altair` source files under a project tree. |
| `manifest` | Reads `build.altair` and computes a SHA-256 fingerprint over its exact bytes. |
| `inspect` | Composes discovery, manifest loading, and source collection into a read-only `ProjectInspection`. |

The project layer does not parse manifest configuration yet. The Phase 2 DSL
frontend parses manifest syntax; Phase 3 adds semantic validation and converts
it into a project model.

### Platform (`src/platform/`)

| Module | Responsibility |
|---|---|
| `console` | Standard output and error writing, delegated to Nirqoba `io`. |
| `host` | Declares the verified host target triple and provides host facts. Isolates the missing compile-time target query. |
| `command` | Runs an executable with an explicit argument vector, captures stdout/stderr separately, and maps startup failures to structured errors. |

No module outside `src/platform/` constructs process invocations or writes
directly to standard streams.

### Toolchain (`src/toolchain/`)

| Module | Responsibility |
|---|---|
| `compiler` | Probes an executable for a `Nirqoba version <token>` banner and checks minimum `major.minor` requirements. Uses the platform command boundary. |

### CLI (`src/cli/` and `src/main.nrqba`)

| Module | Responsibility |
|---|---|
| `parser` | Interprets the argument vector into a typed `Invocation`. |
| `render` | Pure rendering of global help, per-command help, and the version line. |
| `dispatch` | Pure evaluation to an `Outcome`, then writing output and returning an exit code. |

## Planned subsystems

These directories do not exist yet; they are architectural commitments for later
phases, not implemented functionality.

| Subsystem | Planned responsibility | Phase |
|---|---|---|
| Semantic analysis | Validate declarations, properties, types, values, and context; produce diagnostics. | 3 |
| Project model | Strongly typed, normalized project representation independent of parser internals. | 3 |
| Graph | Dependency and task graph representation with deterministic ordering. | 4 |
| Planner | Convert the project model into an executable build plan; no process invocation. | 4 |
| Executor | Run the plan with correct scheduling and failure propagation. | later |
| Cache | Content-addressed artifact and input tracking. | later |
| Dependencies | Dependency declarations, constraints, resolution, and lockfiles. | later |
| Toolchains | Language-specific compiler and linker adapters behind a common interface. | later |

## Boundary rules

1. The frontend never executes build operations or interprets project semantics.
2. The planner never spawns processes directly; execution belongs to the
   executor through toolchain adapters.
3. Toolchains are replaceable and communicate through explicit interfaces.
4. Platform-specific behavior stays inside `src/platform/`.
5. Diagnostics are structured values until the CLI rendering boundary.
