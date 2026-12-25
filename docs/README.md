# Altair Documentation

## Getting started

- [CLI reference](cli-reference.md) — Commands, options, exit codes, and diagnostics for `altair 0.1.39-rc`.
- [Release candidate notes](development/release-candidate-notes.md) — What `0.1.39-rc` provides, verified results, limitations, and deferred scope.

## Guides

- [Debug and Release builds](guides/debug-release.md) — Built-in and declared profiles and how they map to compiler settings.
- [Library linking](guides/library-linking.md) — `linker.libraries`, `linker.options`, `compiler.module_paths`, and limitations.
- [Windows installation](guides/windows-installation.md) — Packaging, install, verify, PATH, permissions, and uninstall.

## Architecture

- [Overview](architecture/overview.md) — Layering, implemented components, and verified Nirqoba capabilities.
- [Subsystems](architecture/subsystems.md) — Responsibilities and boundaries of each subsystem, including semantic analysis, the project model, build planning, execution, and the Nirqoba backend.
- [Build graph and planner](architecture/build-graph.md) — Phase 4 task model, flat tables, deterministic dependency graph, planner, diagnostics, and plan rendering through Phase 7 host/output checks.
- [Incremental builds](architecture/incremental-build.md) — Phase 6 task fingerprinting (v2), persistent `.altair/build-state.txt` format and recovery, incremental executor invalidation, CLI reporting, test coverage, and benchmark results.
- [Design decisions](architecture/design-decisions.md) — Durable architectural decisions and rationale, including Phase 3 path/model/loader, Phase 4 planning, Phase 5 execution, Phase 6 incremental builds, and Phase 7 configuration, lifecycle, CLI, and distribution decisions.
- [CLI architecture](architecture/cli.md) — Command-line structure, modules, command handlers, exit codes, and diagnostics.
- [DSL preparation](specifications/altair-dsl-preparation.md) — Phase 1 confirmed direction for the `.altair` language.

## Language

- [Specification](language/specification.md) — Authoritative `.altair` source model, lexical rules, grammar, AST, recovery, frontend diagnostics, semantic manifest rules, project model, path semantics, and loader API.
- [Reference](language/reference.md) — Practical `.altair` manifest guide, complete example, paths, diagnostics, and usage.
- [Scripting and configuration model](language/scripting.md) — Why procedural scripting is unavailable and the supported declarative/profile configuration model.

## Development

- [Building](development/building.md) — Compiling and running the `altair` executable.
- [Testing](development/testing.md) — Static checks, in-process test programs, executable smoke tests, acceptance suite, installation test, and benchmarks.
- [Version history](development/version-history.md) — Milestones and version increments.

## Deferred work

The missing Nirqoba capabilities that constrain Altair are recorded in
[`TODO.md`](TODO.md).
