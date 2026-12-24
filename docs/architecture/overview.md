# Altair Architecture Overview

Altair is a build system and development infrastructure platform implemented in
Nirqoba. This document describes the Phase 1 foundation, the Phase 2 `.altair`
frontend, and the Phase 3 semantic analyzer and project model: the module
boundaries, dependency direction, and the guarantees each layer provides.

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
  -> platform boundaries (src/platform/)
       -> Nirqoba stdlib io / process
       -> host target declaration
  -> toolchain probe (src/toolchain/)
       -> platform command boundary
```

Dependencies point downward. The language frontend never imports CLI or
project code, the project layer never imports CLI code, and the platform layer
never imports product policy.

## Current implemented components

| Area | Modules | State |
|---|---|---|
| CLI | `src/cli/{parser,dispatch,render}`, `src/core/command` | Working help, version, command help, structured diagnostics, exit codes |
| Core | `src/core/{config,diagnostic,exit_code,version}` | Severity/location diagnostics, source context rendering, numeric version parsing and comparison |
| Language | `src/language/{source,source_file,token,frontend_diagnostics,lexer,ast,ast_render,parser,frontend}` | `.altair` tokens, nested-comment lexer, flat AST with locations, canonical renderer, recovery parser, and ordered frontend diagnostics |
| Project | `src/project/{layout,discovery,identity,sources,manifest,manifest_text,inspect,paths,model,semantic_diagnostics,semantic,loader}` | Manifest-relative layout, upward project discovery, project/package name validation, source collection, verbatim manifest text and SHA-256 fingerprint, read-only inspection, pure lexical manifest path resolution, typed project model, located `SEM*` diagnostics, semantic validation, and the load-and-analyze pipeline |
| Platform | `src/platform/{console,host,command}` | Portable stdout/stderr, declared verified host target, argument-vector process execution |
| Toolchain | `src/toolchain/compiler` | Compiler availability probe and minimum-version check |

Commands `init`, `new`, `build`, and `clean` are registered but not
implemented; they report `CLI010` and exit with code 3.

## Current out of scope

- Build graph construction, planning, execution, caching, and dependency
  resolution.
- Workspace and package management.
- Cross-platform builds beyond the verified Windows x64 host.

## Verified Nirqoba capabilities

Nirqoba 1.1-stable on `x86_64-pc-windows-msvc` provides the capabilities Altair
uses in this phase:

- `io.write_stdout` / `io.write_stderr` for portable standard streams.
- `process.Command` / `Process` / `Output` / `SpawnError` for argument-vector
  execution with separate output capture.
- `fs` walk, read/write text, temporary directories, directory creation, and
  removal.
- `path.join`, `path.normalize`, and path component helpers.
- `hash.sha256_string`, `hash.digest_hex`, and SHA-512 hashing.
- `result`, `list`, `string`, `string_builder`, and `env` helpers.
- `parse_int`, `parse_float`, and `substring` used by the frontend.

Missing capabilities that constrain later phases are tracked in
[`../TODO.md`](../TODO.md).
