# Altair Architecture Overview

Altair is a build system and development infrastructure platform implemented in
Nirqoba. This document describes the Phase 1 foundation, the Phase 2 `.altair`
frontend, the Phase 3 semantic analyzer and project model, the Phase 4
build-model, graph, and planning layer, the Phase 5 sequential executor and
Nirqoba compiler backend, and the Phase 6 deterministic fingerprinting,
persistent build state, and incremental executor: the module boundaries,
dependency direction, and guarantees each layer provides.

## Design goals

- **Nirqoba-first.** All product logic is written in Nirqoba. Native
  operating-system integration is permitted only behind explicit boundaries.
- **Correctness before speed.** Build decisions must be explainable and
  reproducible; cache and incremental paths must never reuse stale artifacts.
- **Explicit boundaries.** Parsing, project discovery, planning, execution, and
  toolchain invocation are separate concerns. A layer depends only on layers
  below it.
- **Deterministic behavior.** File discovery is sorted, diagnostic ordering is
  stable, and version comparison is numeric rather than lexical.
- **No silent failure.** Unsupported requests produce structured diagnostics and
  a non-zero exit code.

## Layering

```text
CLI (src/main.nrqba, src/cli/)
  -> core configuration, diagnostics, versioning (src/core/)
  -> project foundation (src/project/)
       -> .altair frontend (src/language/)
            -> source primitives, lexer, parser, AST, renderer, diagnostics
       -> semantic analyzer, lexical path resolution, structured model
       -> manifest text reading and project loading
       -> filesystem / path (Nirqoba stdlib)
  -> build model, graph, planner, executor (src/build/)
       -> task model and flat task tables
       -> deterministic DAG construction and validation
       -> plan value model and pure-text renderer
       -> sequential dependency-aware executor
       -> deterministic task fingerprinting (fingerprint)
       -> versioned persistent build state (build_state)
       -> output safety checks and safe cleaner
  -> platform boundaries (src/platform/)
       -> Nirqoba stdlib io / process
       -> host target declaration
  -> toolchain backend and probe (src/toolchain/)
       -> Nirqoba source discovery and compiler backend
       -> platform command boundary
```

Dependencies point downward. The language frontend never imports CLI or
project code, the project layer never imports CLI code, and the platform layer
never imports product policy.

## Current implemented components

| Area | Modules | State |
|---|---|---|
| CLI | `src/cli/{parser,dispatch,render,commands}`, `src/core/command` | Working help, version, command help, structured diagnostics, exit codes, and real `build`/`run`/`clean` handlers |
| Core | `src/core/{config,diagnostic,exit_code,version}` | Severity/location diagnostics, source context rendering, numeric version parsing and comparison |
| Language | `src/language/{source,source_file,token,frontend_diagnostics,lexer,ast,ast_render,parser,frontend}` | `.altair` tokens, nested-comment lexer, flat AST with locations, canonical renderer, recovery parser, and ordered frontend diagnostics |
| Project | `src/project/{layout,discovery,identity,sources,manifest,manifest_text,inspect,paths,model,semantic_diagnostics,semantic,loader}` | Manifest-relative layout, upward project discovery, project/package name validation, source collection, verbatim manifest text and SHA-256 fingerprint, read-only inspection, pure lexical manifest path resolution, typed project model, located `SEM*` diagnostics, semantic validation, and the load-and-analyze pipeline |
| Build | `src/build/{task,artifact,build_model,graph,graph_diagnostics,plan,planner,plan_diagnostics,plan_render,fingerprint,build_state,executor,execution_diagnostics,output_safety,cleaner}` | Build task model and flat task tables, artifact naming, build model and profile application, explicit dependency DAG with structural/cycle validation (`GRAPH001`-`GRAPH007`), deterministic topological planning (`PLAN001`-`PLAN003`), inspectable plan model and pure-text renderer; deterministic content-based SHA-256 task fingerprints, versioned project-local build state with validation and recovery, sequential dependency-aware executor (`EXEC001`-`EXEC010`) with verified up-to-date reuse and rebuild reasons, lexical output-safety checks, and safe output/state cleaning |
| Platform | `src/platform/{console,host,command}` | Portable stdout/stderr, declared verified host target, argument-vector process execution with optional working directory, environment overrides, and abnormal-exit reporting |
| Toolchain | `src/toolchain/{compiler,nirqoba_backend}` | Compiler availability probe, minimum-version check, Nirqoba source discovery, and explicit-argument Nirqoba build invocation |

Commands `build`, `run`, and `clean` execute real work for Nirqoba projects on
Windows x64: `build` plans and runs the incremental executor (or renders the
plan with `--dry-run`; `--clean` ignores prior state), reporting per-task
rebuild reasons and an incremental summary, `run` executes the verified
artifact with program arguments after `--`, and `clean` removes the safely
contained output directory and Altair's build state while preserving
unrelated data. `init` and `new` remain registered but unimplemented and report
`CLI010` with exit code 3.

## Current out of scope

- Remote or shared caches, dependency resolution, parallel execution, and
  external-language toolchains.
- Workspace and package management.
- Cross-platform builds beyond the verified Windows x64 host.
- Language-level import/header dependency tracking (the Nirqoba compiler emits
  no dep-info; incremental builds hash all discovered sources instead).

## Verified Nirqoba capabilities

Nirqoba 1.1-stable on `x86_64-pc-windows-msvc` provides the capabilities Altair
uses in this phase:

- `io.write_stdout` / `io.write_stderr` for portable standard streams.
- `process.Command` / `Process` / `Output` / `SpawnError` for argument-vector
  execution with separate output capture.
- `fs` walk, read/write text, metadata, rename, temporary directories,
  directory creation, and removal (used for temp-file-plus-rename state
  replacement; true atomic guarantees remain a documented limitation).
- `path.join`, `path.normalize`, and path component helpers.
- `hash.sha256_string`, `hash.digest_hex`, and SHA-512 hashing.
- `result`, `list`, `string`, `string_builder`, and `env` helpers.
- `parse_int`, `parse_float`, and `substring` used by the frontend.

Missing capabilities that constrain later phases are tracked in
[`../TODO.md`](../TODO.md).
