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
| `semantic_diagnostics` | Stable `SEM001`-`SEM014` codes and located semantic error construction. |
| `semantic` | Validates a parsed `.altair` document, builds a partial or complete `ProjectModel`, and returns located diagnostics. Never touches the filesystem or executes behavior. Validates self-contained compiler option flags and resolves `compiler.module_paths`, `linker.libraries`, and `output.filename`. |
| `loader` | Composes verbatim manifest reading with frontend and semantic analysis into `LoadedProject`. Manifest fingerprinting is not part of this pipeline yet (see `docs/TODO.md` §5.7). |

The project layer validates and models manifest configuration. Phase 4 build
planning and Phase 5 execution consume the project model from `src/build/`;
dependency resolution and external-language compilation remain later phases.

### Platform (`src/platform/`)

| Module | Responsibility |
|---|---|
| `console` | Standard output and error writing, delegated to Nirqoba `io`. |
| `host` | Declares the verified host target triple and provides host facts. Isolates the missing compile-time target query. |
| `command` | Runs an executable with an explicit argument vector and optional working directory/environment overrides, captures stdout/stderr separately, distinguishes abnormal termination, and maps startup failures to structured errors. |

No module outside `src/platform/` constructs process invocations or writes
directly to standard streams.

### Toolchain (`src/toolchain/`)

| Module | Responsibility |
|---|---|
| `compiler` | Probes an executable for a `Nirqoba version <token>` banner and checks minimum `major.minor` requirements. Uses the platform command boundary. |
| `nirqoba_backend` | Discovers Nirqoba sources across include/exclude patterns and builds the explicit argument vector for `nirqoba build` using only verified flags, forwarding optimization/debug options, manifest compiler options, `--module-path <dir>` for each module path, `--link-lib <lib>` for each library, and `--link-arg <entry>` for each linker option, then invokes it through the platform command boundary. |

### Build (`src/build/`)

| Module | Responsibility |
|---|---|
| `task` | `TaskKind`, `TaskSpec`, and flat-column `TaskTable` storage with reconstruction and copy helpers. |
| `artifact` | Pure artifact filename and path resolution from output kind, project name, platform, configuration, and explicit `output.filename`. |
| `build_model` | Copies project configuration into a planner-owned `BuildModel`, applies declared or built-in profiles, and generates planned tasks. |
| `graph` | Explicit directed dependency graph over tasks with structural validation, cycle detection (`GRAPH001`-`GRAPH007`), and deterministic Kahn min-heap topological ordering. |
| `graph_diagnostics` | Stable graph diagnostic codes and located error construction. |
| `plan` | `BuildPlan`, `PlanTask`, `PlanOptions`, and `PlanResult`; ordered task reconstruction and `describe_order`. |
| `planner` | `plan_project`: planning input validation, target/profile resolution (`PLAN001`-`PLAN003`) including built-in `debug`/`release` profiles and profile hints, output-kind and host platform/architecture checks (`PLAN004`/`PLAN005`), task generation, graph construction, and plan assembly. |
| `plan_diagnostics` | Stable planning diagnostic codes (`PLAN001`-`PLAN005`) and located error construction. |
| `plan_render` | Pure deterministic plain-text rendering of an inspected plan. |
| `fingerprint` | Deterministic, content-based SHA-256 task fingerprints (version v2) over canonical length-prefixed field streams with version marker, per-kind domains, sorted source paths, source content identities, compiler/plan/profile/target/manifest/host/environment context, module paths, libraries, upstream fingerprints, and file content hashing helpers. |
| `build_state` | Persistent versioned build state at `.altair/build-state.txt`: line-oriented escaped format, association header (project/root/target/profile), strict parser with malformed/outdated/mismatched classification, temp-write-plus-rename save with strict-root checks, and state-only cleanup preserving unrelated `.altair` files. |
| `executor` | Sequential dependency-aware execution over a validated `BuildPlan`: preflight validation, pending/running/succeeded/failed/skipped/up-to-date states, incremental fingerprint/state reuse with output size and SHA-256 verification, per-task rebuild reasons, stale-artifact removal, failure propagation, compiler output capture, artifact verification, and `execute_plan_incremental` alongside the non-incremental `execute_plan`. |
| `execution_diagnostics` | Stable `EXEC001`-`EXEC010` codes and execution error construction. |
| `output_safety` | Lexical checks that output and artifact paths stay within safe project-relative boundaries. |
| `cleaner` | Safe output-directory removal using the output-safety policy, combined with state cleanup by the CLI. |

The planner constructs and inspects plans only; execution is a separate
concern. Generation marks tasks with a verified execution path (Nirqoba
discovery, compilation, linking, and aggregate target) as
`execution_supported = true`; unsupported tasks remain planned-only and are
rejected by executor preflight. Incremental execution decides reuse from
fingerprints plus verified state and outputs, never from a prior success
record alone; see [`incremental-build.md`](incremental-build.md). Flat-column
storage avoids introducing new `List<NewStruct>` instantiations while Nirqoba
`NRQ3041` is open (see `docs/TODO.md` §5.7).

### CLI (`src/cli/` and `src/main.nrqba`)

| Module | Responsibility |
|---|---|
| `parser` | Interprets the argument vector into a typed `Invocation`, including `CommandRequest` options, `run -- <args...>`, and `init`/`new` name and directory arguments. |
| `render` | Pure rendering of global help, per-command help, and the version line. |
| `commands` | Real `init`, `new`, `build`, `plan`, `run`, and `clean` handlers returning `CommandOutcome` with separate stdout/stderr. |
| `dispatch` | Pure evaluation to an `Outcome`, then command execution or output writing and returning an exit code. |

## Planned subsystems

These capabilities do not exist yet; they are architectural commitments for
later phases, not implemented functionality.

| Subsystem | Planned responsibility | Phase |
|---|---|---|
| Cache (extension) | Remote/shared artifact caches, cross-machine keys, compiler dep-info-based fine-grained invalidation, and file locking. Local fingerprints and persistent project state are implemented in Phase 6. | later |
| Dependencies | Dependency declarations, constraints, resolution, and lockfiles. | later |
| External toolchains | Language-specific compiler and linker adapters beyond Nirqoba behind a common interface. | later |

## Boundary rules

1. The frontend never executes build operations or interprets project semantics;
   semantic validation lives in the project layer and never touches the
   filesystem or executes behavior.
2. The planner never spawns processes directly; execution belongs to the
   executor through toolchain adapters.
3. Toolchains are replaceable and communicate through explicit interfaces.
4. Platform-specific behavior stays inside `src/platform/`.
5. Diagnostics are structured values until the CLI rendering boundary.
