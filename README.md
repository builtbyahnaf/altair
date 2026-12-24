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
| `altair new` | Create a new project |
| `altair init` | Initialize an existing directory |
| `altair build` | Build a project or workspace |
| `altair run` | Build and execute a target |
| `altair check` | Validate project configuration and sources |
| `altair test` | Run project tests |
| `altair clean` | Remove generated build artifacts |
| `altair add` | Add a dependency |
| `altair update` | Update dependencies |
| `altair tree` | Inspect dependency relationships |
| `altair package` | Package build outputs |

These commands describe the intended interface. Only the initial command surface is currently registered; run `altair --help` for the commands and options available in the current build.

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
project model, and the load-and-analyze pipeline. Phase 4 adds the planning-only
build layer: task model and flat tables, artifact naming, build model and
profile application, explicit dependency graph validation, deterministic
topological planning, located `GRAPH*`/`PLAN*` diagnostics, and a pure-text
plan renderer. The authoritative rules and API are documented in the
[language specification](docs/language/specification.md), with a practical
[language reference](docs/language/reference.md); Phase 4 is described in
[build graph and planner](docs/architecture/build-graph.md). Phase 1 provides
the filename, canonical layout, manifest loading, and content fingerprinting.

The manifest describes project metadata, author information, sources and
assets, external C/C++ source configuration, dependencies, build profiles,
output settings, and compiler/linker options. Semantic validation produces
located `SEM*` diagnostics and a structured project model; Phase 4 produces an
inspectable build plan from a valid project model. Plan execution, toolchain
invocation, and artifact creation are not implemented yet.

---

## Development Status

Altair is an evolving project in early development.

Phase 1 (project foundation and architecture), Phase 2 (`.altair` language frontend), Phase 3 (`.altair` semantic analysis and project model), and Phase 4 (planning-only build model, dependency graph, and deterministic planner) are implemented:

- `Nirqoba.toml` compiler manifest, `src/` implementation, `tests/`, `scripts/`, and `docs/`.
- A working CLI with `--help`/`-h`, `--version`/`-V`, per-command help, structured diagnostics on stderr, and consistent exit codes.
- A command registry covering `init`, `new`, `build`, and `clean`. These commands are recognized but not implemented yet; they report that status on stderr and exit with code 3.
- Diagnostic severity, source locations, source-context caret rendering, and centralized code-to-exit-code mapping.
- Foundation modules for `.altair` source primitives, canonical project layout (`build.altair`), project discovery, project and package name validation, source collection, verbatim manifest loading with SHA-256 fingerprinting, and read-only project inspection.
- The `.altair` frontend: flat tokens, nested-comment lexer, strings and numeric literals, flat AST with locations, canonical renderer, recovery parser with bounded nesting, ordered lexical/syntax diagnostics, and valid/invalid/recovery fixtures with tests.
- Phase 3 semantic analysis: manifest schema validation for project identity, author, sources/assets, external C/C++ configuration, dependencies, profiles, output, and tool options; located `SEM001`-`SEM013` diagnostics; pure lexical manifest-relative paths with separate existence checks; structured project model with type-safe defaults; load-and-analyze pipeline; and valid/invalid semantic fixtures with tests.
- Phase 4 build planning: typed task model and flat task tables, artifact naming, build model and profile option application, explicit directed dependency graph with structural and cycle validation (`GRAPH001`-`GRAPH007`), deterministic Kahn min-heap topological ordering, target/profile planning diagnostics (`PLAN001`-`PLAN003`), and a pure-text inspection renderer that clearly marks plans as planned-only. No build task is executed yet.
- Platform boundaries for portable stdout/stderr (`io`), argument-vector process execution, host target declaration, and compiler probing with minimum-version checks.
- Automated tests: warning-clean static check, in-process tests via `nirqoba test`, and executable smoke tests against the compiled `altair.exe`.

Not yet implemented: build execution, incremental caching, dependency and package management, workspace management, toolchain execution, wiring `build`/`run`/`clean` to the planner and executor, and the remaining planned CLI commands. Manifest loader fingerprinting is deferred until a recorded Nirqoba generic-instantiation limitation is fixed. Windows x64 is the only verified build target at present; missing Nirqoba capabilities and the recorded compiler defects are tracked in [`docs/TODO.md`](docs/TODO.md).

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
