# Altair

### A Unified Build System for the Next Generation of Software

**Altair** is a modern, extensible build system and development infrastructure platform, built with Nirqoba.

Designed around a unified build architecture, Altair aims to bring compilation, dependency management, toolchain orchestration, project configuration, and software packaging into one cohesive environment.

Rather than restricting projects to a single compiler or programming language, Altair is designed to accommodate multiple languages, compiled libraries, external toolchains, and heterogeneous development environments through a consistent build interface.

**One build system. Multiple technologies. One unified ecosystem.**

---

## Vision

Modern software development increasingly involves multiple programming languages, compilers, libraries, and platform-specific toolchains. A single project may combine native code, managed languages, external dependencies, generated sources, and specialized compilation pipelines.

Managing these components often requires multiple disconnected tools, configuration formats, and build workflows.

Altair aims to address this fragmentation.

Its goal is to provide a unified infrastructure layer where different technologies can participate in the same project and build environment without forcing them to abandon their existing ecosystems.

Altair is designed to make complex software projects easier to configure, build, test, manage, and distribute.

## Core Philosophy

Altair is guided by several principles:

- **Unified orchestration:** Coordinate different compilers, linkers, libraries, and toolchains through a cohesive build architecture.
- **Language interoperability:** Accommodate projects that combine multiple programming languages and compiled components.
- **Native integration:** Provide first-class support for Nirqoba and its compilation ecosystem.
- **Performance:** Prioritize efficient build scheduling, incremental compilation, caching, and parallel execution.
- **Reproducibility:** Make build results predictable through controlled dependencies, configurations, and toolchain environments.
- **Extensibility:** Allow new languages, toolchains, platforms, and build capabilities to integrate without redesigning the entire system.
- **Developer experience:** Provide an intuitive command-line interface, readable project manifests, actionable diagnostics, and consistent workflows.
- **Platform awareness:** Support native operating-system capabilities while maintaining a portable architecture.

## Architecture and Capabilities

Altair is intended to evolve around several interconnected subsystems.

### 1. Project and Workspace Management

A unified project model for organizing source files, libraries, build configurations, dependencies, and multiple targets.

Planned capabilities include:

- Project initialization and scaffolding.
- Workspace and multi-package management.
- Configurable build targets.
- Project metadata and configuration.
- Target-specific settings.
- Build profiles and environment configurations.

### 2. Build Orchestration

A central build engine responsible for determining what needs to be built, in what order, and using which tools.

Planned capabilities include:

- Dependency-aware build graphs.
- Incremental builds.
- Parallel task scheduling.
- Build artifact management.
- Build configuration and profiles.
- Failure propagation and recovery.
- Cross-target build orchestration.

### 3. Multi-Language and Toolchain Integration

Altair is not intended to be limited to a single compiler.

Its architecture is designed to support multiple compilation environments through dedicated language and toolchain integrations.

Potential integrations include:

- Nirqoba.
- C and C++.
- Rust.
- JVM-based languages.
- Other compiled languages and specialized toolchains.

External toolchains can be integrated through well-defined interfaces, while native integrations can provide deeper compiler awareness and more efficient build coordination.

### 4. Dependency and Package Management

A dependency management system designed to handle libraries, packages, compiled artifacts, and external components.

Planned capabilities include:

- Dependency declaration and resolution.
- Version constraints.
- Dependency graphs.
- Local and remote packages.
- Package registries.
- Integrity verification.
- Lockfiles and reproducible dependency resolution.
- Dependency caching.

### 5. Compilation and Linking

Altair aims to coordinate the compilation and linking stages across different languages and toolchains.

This includes:

- Compiler invocation and configuration.
- Source-to-artifact tracking.
- Static and dynamic library integration.
- Linking and symbol resolution.
- Cross-language build coordination.
- Custom compilation pipelines.

### 6. Caching and Performance

Build performance is a foundational architectural concern.

Altair aims to minimize unnecessary work through:

- Content-aware build tracking.
- Incremental rebuild decisions.
- Local artifact caching.
- Parallel execution.
- Dependency graph optimization.
- Efficient filesystem operations.
- Potential remote build-cache integration.

Correctness and reproducibility take priority over unsafe caching shortcuts.

### 7. Testing and Development Workflows

Altair is intended to provide a consistent development workflow beyond compilation.

Planned commands and capabilities include testing, validation, execution, cleanup, packaging, and project inspection.

### 8. Platform and Toolchain Abstraction

Altair will provide a platform-aware infrastructure layer for interacting with operating systems, compilers, linkers, SDKs, and external development tools.

The architecture should preserve access to native platform capabilities without coupling the entire build engine to one operating system.

---

## Technology

Altair is built using **Nirqoba**.

Nirqoba serves as the primary implementation language for the project. Altair is intended to leverage its native language features, standard library, memory-management facilities, concurrency capabilities, and system interfaces.

External compilers, linkers, libraries, and toolchains may be integrated where appropriate.

The implementation language and the languages supported by the build system are separate concerns. Altair's internal implementation is Nirqoba, while its build architecture is intended to accommodate a broader software ecosystem.

---

## Command-Line Interface

Altair is designed around a straightforward command-line experience.

The intended command structure includes:

| Command | Purpose |
|---|---|
| `altair new` | Create a new project in a new directory (implemented) |
| `altair init` | Initialize an existing directory (implemented) |
| `altair build` | Build a project or workspace (implemented) |
| `altair plan` | Inspect the build plan without executing tasks (implemented) |
| `altair run` | Build and execute a target (implemented) |
| `altair clean` | Remove generated build artifacts (implemented) |
| `altair check` | Validate project configuration and sources (planned) |
| `altair test` | Run project tests (planned) |
| `altair add` | Add a dependency (planned) |
| `altair update` | Update dependencies (planned) |
| `altair tree` | Inspect dependency relationships (planned) |
| `altair package` | Package build outputs (planned) |

The current build (`0.1.39-rc`) registers and implements `init`, `new`, `build`, `plan`, `run`, and `clean` for Nirqoba projects on Windows x64. Run `altair --help` and `altair <command> --help` for the full option list, and see the [CLI reference](docs/cli-reference.md) for details. The remaining commands are planned and are not registered yet.

---

## Building and Testing

Altair is implemented in Nirqoba and is currently verified with Nirqoba 1.1-stable on Windows x64.

From the repository root:

```powershell
nirqoba build
.\altair.exe --help
```

Run the automated test suite (warning-clean static check, in-process Nirqoba
tests, and executable smoke tests):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

Run the 13-scenario acceptance suite against the real example projects in
`examples/` (including Debug/Release builds, incremental rebuilds, failure
cases, paths with spaces, and an installed executable resolved through PATH):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\acceptance.ps1
```

Run the incremental-build benchmark (real multi-module fixture covering
default, Debug, and Release profiles; prints elapsed time,
executed/up-to-date/skipped counts, and compiler launches):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\benchmark.ps1
```

Build a distributable `dist\altair.exe`, test installation in isolation, and
install/uninstall on Windows (see
[docs/guides/windows-installation.md](docs/guides/windows-installation.md)):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test-install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\verify-install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\uninstall.ps1
```

Native GUI and CLI installers (`AltairSetup_x86_64.exe` and
`AltairSetupCLI_x86_64.exe`) are built from `windows_installer\`; see
[`windows_installer/README.md`](windows_installer/README.md).

See `docs/development/` for build and test details.

---

## Project Configuration

Altair is intended to use a readable, structured project manifest.

Altair projects use the `.altair` DSL with `build.altair` as the default
manifest filename:

```text
my-project/
├── build.altair
├── src/
├── tests/
└── build/
```

Phase 2 implements the `.altair` language frontend: tokens, lexer, AST,
recovery parser, diagnostics, and canonical rendering. Phase 3 adds manifest
semantic validation, manifest-relative lexical path resolution, the structured
project model, and the load-and-analyze pipeline. Phase 4 adds the planning
layer: task model and flat tables, artifact naming, build model and profile
application, explicit dependency graph validation, deterministic topological
planning, located `GRAPH*`/`PLAN*` diagnostics, and a pure-text plan renderer.
Phase 5 wires execution: a sequential dependency-aware executor, a Nirqoba
compiler backend, safe output layout checks and cleaning, and real `build`,
`run`, and `clean` commands on Windows x64. Phase 6 makes builds incremental:
deterministic content-based task fingerprints, versioned project-local state
in `.altair/build-state.txt`, verified up-to-date reuse, rebuild reasons, an
incremental summary line, and `build --clean`. The authoritative rules and API
are documented in the [language specification](docs/language/specification.md),
with a practical [language reference](docs/language/reference.md); planning is
described in [build graph and planner](docs/architecture/build-graph.md),
incremental builds in
[incremental builds, fingerprinting, and state](docs/architecture/incremental-build.md),
and the command surface in [CLI architecture](docs/architecture/cli.md) and the
[CLI reference](docs/cli-reference.md).

Phase 7 (`0.1.39-rc`) makes Altair a release candidate for real Nirqoba
projects on Windows x64. Build configuration supports declared and built-in
`debug`/`release` profiles (`optimization`, `debug_info`, profile
`compiler_options` and `linker_options`), `compiler.module_paths`,
`compiler.options` (validated against verified self-contained Nirqoba flags),
`linker.libraries`, `linker.options`, and output directory/`output.filename`.
The manifest DSL remains strictly declarative: scripts, conditionals, and
procedures are not supported; see
[scripting and configuration](docs/language/scripting.md) for the exact
blocker and the supported profile-based configuration model. Platform and
archive limitations are tracked in [`docs/TODO.md`](docs/TODO.md). See the
[Debug/Release guide](docs/guides/debug-release.md),
[library linking guide](docs/guides/library-linking.md), and
[Windows installation guide](docs/guides/windows-installation.md).

The manifest describes project metadata, author information, sources and
assets, external C/C++ source configuration, dependencies, build profiles,
output settings, and compiler/linker options. Semantic validation produces
located `SEM*` diagnostics and a structured project model; Phase 4 produces an
inspectable build plan from a valid project model; Phase 5 executes plans for
Nirqoba sources and verifies the resulting executable; Phase 6 skips tasks
whose fingerprint and verified outputs match a prior successful record, reports
why others rebuild, and records only verified successes; Phase 7 forwards
module paths, libraries, and linker options, enforces host/output platform
compatibility, removes stale artifacts on every failure path, and adds the
`plan`, `init`, and `new` commands. Because the Nirqoba compiler emits no
dependency information, incremental correctness hashes all discovered sources;
language-level import tracking is not claimed. Remote caches, dependency
management, parallel execution, external-language compilation, procedural
build scripting, and the remaining planned commands are not implemented yet.

---

## Development Status

Altair `0.1.39-rc` is a release candidate for real Nirqoba projects on
Windows x64. Phases 1 through 7 are implemented:

Phase 1 (project foundation and architecture), Phase 2 (`.altair` language frontend), Phase 3 (`.altair` semantic analysis and project model), Phase 4 (build model, dependency graph, and deterministic planner), Phase 5 (sequential execution, Nirqoba compiler backend, and real `build`/`run`/`clean`), Phase 6 (incremental builds, deterministic fingerprinting, and persistent build state), and Phase 7 (production build configuration, profiles, library/linker support, lifecycle hardening, `plan`/`init`/`new`, distribution tooling, and the acceptance suite) are implemented:

- `Nirqoba.toml` compiler manifest, `src/` implementation, `tests/`, `scripts/`, and `docs/`.
- A working CLI with `--help`/`-h`, `--version`/`-V`, per-command help, structured diagnostics on stderr, and consistent exit codes.
- A command registry covering `init`, `new`, `build`, `plan`, `run`, and `clean`, all implemented. `plan` is inspection-only; `init` scaffolds an existing directory and `new` scaffolds a new directory; `build` accepts `--target`, `--profile`, `--clean`, and `--dry-run`.
- Diagnostic severity, source locations, source-context caret rendering, and centralized code-to-exit-code mapping, including `CLI005`-`CLI008`, `PLAN004`/`PLAN005`, and `EXEC001`-`EXEC010`.
- Foundation modules for `.altair` source primitives, canonical project layout (`build.altair`), project discovery, project and package name validation, source collection, verbatim manifest loading with SHA-256 fingerprinting, and read-only project inspection.
- The `.altair` frontend: flat tokens, nested-comment lexer, strings and numeric literals, flat AST with locations, canonical renderer, recovery parser with bounded nesting, ordered lexical/syntax diagnostics, and valid/invalid/recovery fixtures with tests.
- Phase 3 semantic analysis: manifest schema validation for project identity, author, sources/assets, external C/C++ configuration, dependencies, profiles, output, and tool options; located `SEM001`-`SEM014` diagnostics; pure lexical manifest-relative paths with separate existence checks; structured project model with type-safe defaults; load-and-analyze pipeline; and valid/invalid semantic fixtures with tests.
- Phase 4 build planning: typed task model and flat task tables, artifact naming, build model and profile option application, explicit directed dependency graph with structural and cycle validation (`GRAPH001`-`GRAPH007`), deterministic Kahn min-heap topological ordering, target/profile planning diagnostics (`PLAN001`-`PLAN003`, extended with `PLAN004`/`PLAN005` in Phase 7), and a pure-text inspection renderer used by `altair build --dry-run`.
- Phase 5 execution: extended argument-vector process boundary with working-directory/environment options and abnormal-exit reporting; sequential dependency-aware executor with pending/running/succeeded/failed/skipped states and failure propagation; preflight validation and stale-artifact removal; lexical output-layout safety and safe `clean`; Nirqoba source discovery and compiler backend over verified flags; real `build`, `run` (with verbatim `-- <args...>` forwarding and child exit-code propagation), and `clean` handlers.
- Phase 6 incremental builds: deterministic SHA-256 task fingerprints over versioned, domain-separated, length-prefixed fields (source paths/content, compiler options/version, profile, target, manifest, host, relevant environment, upstream fingerprints); persistent versioned state at `.altair/build-state.txt` with association checks, strict validation, safe recovery, atomic temp-plus-rename replacement, and path-traversal guards; incremental executor reusing only verified up-to-date tasks and recording failures/skips without false success; per-task rebuild reasons and `incremental summary: executed/up-to-date/skipped/compiler launches`; `build --clean`; `clean` removing output and state while preserving unrelated data; `EXEC010` state-save failure; a 42-check executable smoke suite; focused fingerprint/state tests plus a real-compiler incremental scenario suite (A–Q); and a benchmark script with recorded results.
- Phase 7 production configuration and release candidate: declared and built-in `debug`/`release` profiles, validated compiler options, `compiler.module_paths`, `linker.libraries`, `linker.options`, `output.filename`, and host-platform planning checks (`PLAN004`/`PLAN005`); module/library forwarding in the Nirqoba backend and fingerprint v2; stale-artifact removal on every incremental failure path; `plan`, `init`, and `new` (with `CLI007`/`CLI008`, manifest validation before writing, and overwrite refusal); standalone `dist\altair.exe` packaging, install/verify/uninstall scripts with permission and PATH handling; 11 example projects and a 13-scenario acceptance suite (59 checks); an isolated install/PATH test (16 checks); a 42-check smoke suite; and an extended benchmark covering default, Debug, and Release profiles. Procedural build scripting is intentionally unsupported and documented as blocked; library-artifact production is limited by the verified Nirqoba whole-program workflow.
- Platform boundaries for portable stdout/stderr (`io`), argument-vector process execution, host target declaration, and compiler probing with minimum-version checks.
- Automated tests: warning-clean static check, in-process tests via `nirqoba test`, executable smoke tests against the compiled `altair.exe`, the acceptance suite, and the isolated installation test.

Not yet implemented: remote or shared caching, dependency and package management, workspace management, parallel execution, external C/C++ compilation, procedural build scripting, and the remaining planned CLI commands (`check`, `test`, `add`, `update`, `tree`, `package`). Building static or shared library artifacts is blocked by the verified Nirqoba 1.1 whole-program workflow, while linking external static/import libraries is supported; both are recorded in [`docs/TODO.md`](docs/TODO.md). Incremental invalidation hashes all discovered sources because the Nirqoba compiler provides no dependency information; language-level import tracking is not claimed. Windows x64 is the only verified build target at present; missing Nirqoba capabilities and the recorded compiler defects are tracked in [`docs/TODO.md`](docs/TODO.md).

Features described in this README represent project goals and architectural direction. They should not be interpreted as claims that every capability is already implemented.

Implementation status, supported platforms, build instructions, and release information will be updated as the project progresses.

## Project Principles

Altair will prioritize:

1. Correctness over superficial feature completeness.
2. Architecture over accumulated workarounds.
3. Reproducibility over convenience shortcuts.
4. Performance without compromising safety.
5. Extensibility without unnecessary complexity.
6. Clear diagnostics and predictable behavior.
7. Native Nirqoba integration without sacrificing broader interoperability.

## Relationship with Nirqoba

Altair is an independent project within the Nirqoba ecosystem.

It is designed to serve as Nirqoba's primary build and package-management companion while maintaining its own architecture, command-line interface, project model, and development lifecycle.

The relationship is intentionally similar to that of Cargo and Rust: a dedicated build ecosystem deeply integrated with its native programming language.

## Contributing

Contributions, technical discussions, architecture proposals, and reproducible bug reports are welcome.

Before proposing significant changes, review the project's development guidelines and architectural documentation.

All contributions should prioritize correctness, maintainability, security, and consistency with Altair's long-term design principles.

## License

The project's licensing terms will be specified in the repository's `LICENSE` file.

---

**Altair**

*One system. Many technologies. Unified by design.*
