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

The language layer performs lexical and syntactic analysis only. It never
validates project semantics, interprets paths, or executes behavior. Semantic
validation consumes the resulting AST and diagnostics from `src/project/`.

### Project (`src/project/`)

| Module | Responsibility |
|---|---|
| `layout` | Canonical names (`build.altair`, `src/`, `tests/`, `build/`) and pure lexical path helpers. |
| `discovery` | Searches upward from a start directory for a directory containing `build.altair`. |
| `identity` | Project-name and package-name validation rules. |
| `sources` | Deterministic collection of `.altair` source files under a project tree. |
| `manifest_text` | Reads `build.altair` verbatim through the filesystem contract and describes read failures. |
| `manifest` | Composes `manifest_text` with a SHA-256 fingerprint over the exact manifest bytes. |
| `inspect` | Composes discovery, manifest loading, and source collection into a read-only `ProjectInspection`. |
| `paths` | Pure lexical manifest-relative path and pattern resolution against an explicit root; existence checks are separate helpers. |
| `model` | Strongly typed project representation, defaults, and retained `SourceLocation` metadata (`ProjectModel`, `PathSet`, `BuildProfile`, `OutputConfig`, `ToolOptions`, and related types). |
| `semantic_diagnostics` | Stable `SEM001`-`SEM013` codes and located semantic error construction. |
| `semantic` | Validates a parsed `.altair` document, builds a partial or complete `ProjectModel`, and returns located diagnostics. Never touches the filesystem or executes behavior. |
| `loader` | Composes verbatim manifest reading with frontend and semantic analysis into `LoadedProject`. Manifest fingerprinting is not part of this pipeline yet (see `docs/TODO.md` §5.7). |

The project layer validates and models manifest configuration. Phase 4 build
planning consumes the project model from `src/build/`; execution, dependency
resolution, and toolchain invocation remain later phases.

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

### Build (`src/build/`)

| Module | Responsibility |
|---|---|
| `task` | `TaskKind`, `TaskSpec`, and flat-column `TaskTable` storage with reconstruction and copy helpers. |
| `artifact` | Pure artifact filename and path resolution from output kind, project name, platform, and configuration. |
| `build_model` | Copies project configuration into a planner-owned `BuildModel`, applies profiles, and generates planned tasks. |
| `graph` | Explicit directed dependency graph over tasks with structural validation, cycle detection (`GRAPH001`-`GRAPH007`), and deterministic Kahn min-heap topological ordering. |
| `graph_diagnostics` | Stable graph diagnostic codes and located error construction. |
| `plan` | `BuildPlan`, `PlanTask`, `PlanOptions`, and `PlanResult`; ordered task reconstruction and `describe_order`. |
| `planner` | `plan_project`: planning input validation, target/profile resolution (`PLAN001`-`PLAN003`), task generation, graph construction, and plan assembly. |
| `plan_diagnostics` | Stable planning diagnostic codes and located error construction. |
| `plan_render` | Pure deterministic plain-text rendering of an inspected plan. |

The build layer constructs and inspects plans only. It never spawns processes,
writes artifacts, or claims execution support; generated tasks are explicitly
planned-only. Flat-column storage avoids introducing new `List<NewStruct>`
instantiations while Nirqoba `NRQ3041` is open (see `docs/TODO.md` §5.7).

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
| Executor | Run the plan sequentially with dependency-aware scheduling, task states, and failure propagation. | later |
| Cache | Content-addressed artifact and input tracking. | later |
| Dependencies | Dependency declarations, constraints, resolution, and lockfiles. | later |
| Toolchains | Language-specific compiler and linker adapters behind a common interface. | later |

## Boundary rules

1. The frontend never executes build operations or interprets project semantics;
   semantic validation lives in the project layer and never touches the
   filesystem or executes behavior.
2. The planner never spawns processes directly; execution belongs to the
   executor through toolchain adapters.
3. Toolchains are replaceable and communicate through explicit interfaces.
4. Platform-specific behavior stays inside `src/platform/`.
5. Diagnostics are structured values until the CLI rendering boundary.
