# Altair — Project Context

## 1. Overview

Altair is a unified build system and development infrastructure platform being developed as a first-class companion to Nirqoba.

Its purpose is to provide a cohesive environment for building, managing, compiling, testing, packaging, and distributing software projects involving multiple programming languages, libraries, compilers, and external toolchains.

Altair is inspired by the developer experience and ecosystem integration of established tools such as:

- Cargo
- CMake
- Make
- Gradle

However, Altair is not intended to be a direct clone of any of them.

Its architecture should combine the strengths of established build systems while addressing the challenges of modern multi-language software development.

## 2. Identity and Naming

| Property | Decision |
|---|---|
| Product | Altair |
| CLI executable | `altair` |
| Implementation language | Nirqoba |
| Manifest | `build.altair` (`.altair` DSL) |
| Primary ecosystem | Nirqoba |
| Product category | Build system and development infrastructure |

The name Altair is inspired by the prominent star in the Aquila constellation.

The brand should communicate precision, engineering, ambition, and technological capability.

Use:

- `Altair` in documentation and prose.
- `altair` in CLI commands, filenames, and lowercase identifiers.

## 3. Relationship with Nirqoba

Altair is designed to have a relationship with Nirqoba similar to Cargo's relationship with Rust.

Nirqoba is Altair's implementation language and primary integration target.

Altair must be capable of understanding and managing Nirqoba projects as a first-class language ecosystem.

This includes integration with:

- Nirqoba source files.
- Nirqoba compilation workflows.
- Compiler diagnostics.
- Native libraries.
- Linking.
- Project and workspace structures.
- Build artifacts.
- Dependency management.
- Nirqoba-specific build configurations.

Altair must be implemented in Nirqoba.

External operating-system APIs, native libraries, compilers, linkers, and other toolchains may be used through appropriate interfaces.

The existence of external integrations must not change the primary implementation-language requirement.

## 4. Core Vision

The long-term objective is to establish Altair as a unified build environment capable of managing projects that combine multiple languages and technologies.

For example, a project might contain:

- Nirqoba application code.
- C and C++ libraries.
- Rust components.
- JVM-based components.
- Native system libraries.
- External SDKs.
- Generated source files.
- Platform-specific compilation targets.

Altair should coordinate these components without forcing every language into an identical compilation model.

It should provide common orchestration while preserving language-specific compilation and linking requirements.

The intended architecture is extensible rather than restricted to a predefined list of languages.

## 5. Architectural Direction

The following subsystems are expected to form the foundation of Altair.

### 5.1 CLI

Responsible for command dispatch, argument parsing, terminal interaction, diagnostics, and user-facing workflows.

### 5.2 Project and Workspace Management

Responsible for project initialization, workspace discovery, package organization, metadata, and target configuration.

### 5.3 Manifest System

Responsible for parsing, validating, and interpreting `build.altair` in the `.altair` DSL.

The manifest must have a clearly specified schema and predictable semantics.

### 5.4 Dependency Management

Responsible for dependency declarations, version constraints, resolution, package acquisition, integrity verification, and dependency graphs.

### 5.5 Build Engine

Responsible for constructing and executing build graphs.

Expected capabilities include:

- Dependency-aware scheduling.
- Parallel execution.
- Incremental builds.
- Build invalidation.
- Artifact tracking.
- Build profiles.
- Failure propagation.

### 5.6 Language Integration

Provides dedicated integrations for supported programming languages.

Nirqoba must receive the deepest native integration.

Other languages should use appropriate compiler and toolchain adapters.

### 5.7 Toolchain Management

Responsible for compiler discovery, linker configuration, SDK integration, environment configuration, and external process execution.

### 5.8 Cache and Artifact Management

Responsible for tracking build outputs, validating cached artifacts, avoiding unnecessary rebuilds, and maintaining reliable artifact lifecycles.

### 5.9 Package Management

Responsible for packaging, package metadata, distribution, and registry integration.

### 5.10 Platform Integration

Provides abstractions over operating-system functionality while preserving native platform capabilities.

Windows, Linux, and macOS are relevant long-term targets.

## 6. Performance and Reliability Objectives

Performance is a foundational requirement, not a feature to consider after implementation.

Altair should pursue:

- Efficient build graph algorithms.
- Fine-grained incremental rebuilds.
- Parallel build execution.
- Low-overhead process orchestration.
- Efficient filesystem access.
- Minimal unnecessary allocations.
- Intelligent artifact caching.
- Reproducible build environments.
- Efficient dependency resolution.

Optimizations must preserve correctness.

A cached result must never be reused when relevant build inputs or environmental conditions make it invalid.

## 7. Security Direction

Altair will eventually handle source code, external packages, build scripts, toolchains, archives, and remote registries.

These must be treated as potentially untrusted inputs.

Security architecture should consider:

- Dependency integrity and authenticity.
- Secure package acquisition.
- Path traversal prevention.
- Archive extraction safety.
- Build-script execution boundaries.
- Process invocation safety.
- Environment isolation.
- Cache integrity.
- Manifest validation.
- Resource exhaustion.
- Supply-chain risks.

Security requirements should be incorporated into subsystem design rather than added as superficial checks afterward.

## 8. Development Philosophy

Altair should be developed incrementally, with strong architectural foundations.

Important principles:

1. Implement real functionality rather than placeholders.
2. Prefer explicit interfaces and predictable behavior.
3. Avoid unnecessary architectural complexity.
4. Preserve native Nirqoba implementation.
5. Build missing Nirqoba foundations when required.
6. Avoid unnecessary external dependencies.
7. Verify compiler and standard-library capabilities before using them.
8. Maintain meaningful automated tests.
9. Keep documentation synchronized with implementation.
10. Prioritize long-term maintainability.

## 9. Repository and Source Conventions

- Primary source extension: `.nrqba`.
- Project manifest: `build.altair` (`.altair` DSL).
- Main project documentation: `README.md`.
- Agent instructions: `AGENTS.md`.
- Persistent project context: `CONTEXT.md`.

The repository should maintain clear separation between source code, tests, documentation, examples, and platform integrations.

Avoid introducing directories or abstractions without an implementation purpose.

## 10. Current Product Status

Altair `0.1.39-rc` is a release candidate for real Nirqoba projects on Windows x64. Phase 1 (project foundation and architecture), Phase 2 (`.altair` language frontend), Phase 3 (`.altair` semantic analysis and project model), Phase 4 (build model, graph, and deterministic planner), Phase 5 (sequential execution, Nirqoba compiler backend, and real `build`/`run`/`clean`), Phase 6 (incremental builds, deterministic fingerprinting, and persistent build state), and Phase 7 (production build configuration, profiles, library/linker support, lifecycle hardening, `plan`/`init`/`new`, distribution tooling, and the acceptance suite) are implemented:

- Nirqoba compiler manifest (`Nirqoba.toml`) and source layout under `src/`.
- CLI entry point, argument parsing, command registry, rendering, dispatch, exit-code conventions, and diagnostics with severity and source locations.
- Command surface: `--help`/`-h`, `--version`/`-V`, and registered commands `init`, `new`, `build`, `plan`, `run`, and `clean` — all implemented in Phase 7. `plan` is inspection-only; `init`/`new` scaffold an existing/new directory (validated manifest, overwrite refusal, partial-failure cleanup, `CLI007`/`CLI008`); `build`/`run`/`clean` perform real work (`--target`, `--profile`, `--dry-run`, `build --clean`, `-- <args...>`); `build` reports per-task rebuild reasons and an incremental executed/up-to-date/skipped/compiler-launches summary. `CLI010` remains mapped to exit code 3 but no registered command emits it.
- Language source primitives, canonical `build.altair` layout, project discovery, project and package identity validation, source collection, verbatim manifest loading with SHA-256 fingerprinting, and read-only project inspection.
- Phase 2 `.altair` frontend: flat tokens, nested-comment lexer, string/escape and decimal numeric literals, flat arena AST with source locations, canonical renderer, recursive-descent recovery parser with bounded nesting, `LEX*`/`PARSE*` diagnostics, ordered frontend entry point, and syntax fixtures.
- Phase 3 semantic analysis and project model: schema validation for project identity, author, sources/assets, external C/C++ configuration, dependencies, profiles, output (`kind`, `directory`, `filename`, `platforms`, `architectures`), and tool options (`compiler.options`, `compiler.module_paths`, `linker.options`, `linker.libraries`); located `SEM001`-`SEM014` diagnostics; lexical manifest-relative path and pattern resolution with separate existence checks; structured project model with explicit output defaults; load-and-analyze pipeline (fingerprinting deferred by `NRQ3041`); semantic valid/invalid fixtures and focused tests. `compiler.options` and profile `compiler_options` accept only verified self-contained Nirqoba 1.1 flags; empty entries report `SEM010` and unsupported/control/separated-value entries `SEM014`.
- Phase 4/7 planning: typed task model and flat task tables, artifact naming with explicit `output.filename` override, build model and profile application (declared profiles plus built-in `debug`/`release` used only when not declared), explicit dependency graph with structural/cycle validation (`GRAPH001`-`GRAPH007`), deterministic Kahn min-heap planning, located `PLAN001`-`PLAN005` diagnostics (including non-executable output kind rejection `PLAN004` and host platform/architecture compatibility `PLAN005`), inspectable plan values, and a pure-text plan renderer. Flat-column storage avoids new `List<NewStruct>` instantiations while `NRQ3041` is open.
- Phase 5 execution: extended argument-vector process boundary (working directory, environment overrides, abnormal exits), `EXEC001`-`EXEC010` diagnostics, lexical output-layout safety and safe cleaner, Nirqoba source discovery and compiler backend over verified flags (forwarding module paths as `--module-path`, libraries as `--link-lib`, linker options as `--link-arg <entry>`), sequential dependency-aware executor with pending/running/succeeded/failed/skipped states and failure propagation, stale-artifact removal on every failure path, and real `build`/`run`/`clean` handlers with stream-preserving output, verified-artifact execution, and child exit-code propagation.
- Phase 6 incremental builds: deterministic SHA-256 task fingerprints (version v2 adds `compiler.module_paths` and `linker.libraries`) with versioned canonical fields and domain separation; project-local versioned state at `.altair/build-state.txt` (header `altair-build-state 1`) with association header, strict validation, safe malformed/outdated/mismatched/interrupted recovery, and temp-write-plus-rename replacement; incremental executor reusing only tasks whose fingerprint matches a prior successful record and whose outputs verify by size and SHA-256; per-task rebuild reasons; failed/skipped records never trusted as success; stale-artifact removal; orphan record dropping; `build --clean`; `clean` removing output and state while preserving unrelated data. Because Nirqoba emits no compiler dependency information, invalidation hashes all discovered sources; language-level import tracking is not claimed. No remote cache, parallel scheduling, or dependency resolution yet.
- Phase 7 Windows distribution: `scripts/package.ps1` produces verified `dist\altair.exe`, `README.md`, `LICENSE`, and `SHA256SUMS.txt`; `scripts/install.ps1` installs to a stable directory (default `C:\Program Files\Altair`) with permission checks, staged replacement, version verification, and idempotent user/machine PATH updates; `scripts/verify-install.ps1` and `scripts/uninstall.ps1` complete the workflow; `scripts/test-install.ps1` verifies installation, PATH invocation, arbitrary working directories, and Debug/Release runs in isolation without modifying the real PATH.
- Phase 7 examples and acceptance: 11 example projects under `examples/` and a 13-scenario, 59-check `scripts/acceptance.ps1` suite (minimal, multi-file, library linking, debug, release, custom compiler options, custom output, invalid source, invalid manifest, missing library, incremental, path with spaces, installed PATH executable in Debug and Release). Procedural build scripting is intentionally unsupported and documented as blocked in `docs/language/scripting.md`; building library artifacts is blocked by the verified whole-program Nirqoba workflow (`PLAN004`) while linking external libraries is supported.
- Platform boundaries for portable `io` streams, argument-vector process execution, host target declaration, and compiler probing with minimum-version checks.
- Test infrastructure: warning-clean static check via `scripts/check.ps1`, in-process test programs under `tests/` run by `nirqoba test`, 42-check executable smoke tests in `scripts/smoke.ps1` orchestrated by `scripts/test.ps1`, the acceptance suite, the isolated installation test, and the 10-scenario benchmark.
- Documentation under `docs/` (including the authoritative `.altair` specification and reference, CLI reference, architecture notes, guides for Debug/Release, library linking, and Windows installation, and release-candidate notes) and [`docs/TODO.md`](docs/TODO.md) recording deferred work, missing Nirqoba capabilities, and the recorded compiler defects (`NRQ3041`, `NRQ3037`, and the borrow-summary defect) with their temporary workarounds.

Remote/shared caching, parallel execution, dependency manager, workspace management, external-language compilation, procedural build scripting, library-artifact production, and remaining planned commands (`check`, `test`, `add`, `update`, `tree`, `package`) are not implemented yet. Windows x64 with Nirqoba 1.1-stable is the only verified build target at present.

Do not assume that proposed features are already implemented.

Do not invent version numbers, test results, supported platforms, performance measurements, or compatibility guarantees.

Update this section as the project progresses.

## 11. Important Long-Term Objective

Altair should become a dependable build infrastructure platform capable of coordinating complex software projects across languages, compilers, libraries, and platforms.

Its identity should remain independent while its Nirqoba integration stays first-class.

The objective is not to create another thin wrapper around existing compilers.

The objective is to create a cohesive build ecosystem with its own project model, orchestration engine, dependency infrastructure, and developer experience.

**Altair should make diverse technologies work together without making them become the same technology.**
