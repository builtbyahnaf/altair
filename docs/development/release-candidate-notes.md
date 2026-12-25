# Release Candidate Notes — `0.1.39-rc`

This document summarizes what `0.1.39-rc` provides, what was verified, and
what remains limited or deferred. It is a release candidate for real Nirqoba
projects on Windows x64 (`x86_64-pc-windows-msvc`) with Nirqoba 1.1-stable.

## Capabilities

- **Production build configuration**: declared and built-in `debug`/`release`
  profiles (`optimization`, `debug_info`, `compiler_options`, `linker_options`),
  validated `compiler.options`, `compiler.module_paths`, `linker.libraries`,
  `linker.options`, `output.directory`, and `output.filename`. Profiles combine
  global options with profile options deterministically and are part of task
  fingerprints and build-state association.
- **Real Debug and Release builds**: verified with the actual Nirqoba
  compiler and executed binaries, using only verified compiler flags. Unsupported
  or Altair-controlled options are rejected with located diagnostics (`SEM010`,
  `SEM014`).
- **Library/linker support**: external library names or paths forwarded as
  `--link-lib`, raw linker options forwarded as `--link-arg`, module search
  directories forwarded as `--module-path`. Argument construction is isolated
  in the Nirqoba backend and uses explicit argument vectors.
- **Reliable declarative DSL**: parser, semantic analyzer, and planner remain
  separate stages with located `LEX*`/`PARSE*`/`SEM*`/`PLAN*` diagnostics and
  no silent acceptance or crashes on malformed input. Procedural scripting is
  intentionally unsupported and documented with its blocker in
  [`../language/scripting.md`](../language/scripting.md); profile-based
  declarative configuration is the supported model.
- **Lifecycle hardening**: `Manifest → Load → Parse → Validate → Configure →
  Plan → Execute → Verify → Report`. A failed compile removes any stale
  artifact on every failure branch, so `altair run` never executes an older
  executable after a failed build. Every build-affecting setting participates
  in the fingerprint (fingerprint version v2 adds module paths and libraries).
  Planning rejects non-executable output kinds (`PLAN004`) and output
  platform/architecture lists that omit the running host (`PLAN005`).
- **Complete CLI**: `init`, `new`, `build`, `plan`, `run`, and `clean` are all
  implemented. `plan` is inspection-only; `init` and `new` scaffold a validated
  manifest and source without overwriting existing files and clean up partial
  failures.
- **Windows distribution**: `scripts/package.ps1` builds and verifies
  `dist\altair.exe` plus README, LICENSE, and `SHA256SUMS.txt`;
  `scripts/install.ps1` installs to a stable directory (default
  `C:\Program Files\Altair`) with permission checks, staged replacement,
  `--version` verification, and idempotent PATH updates;
  `scripts/verify-install.ps1` and `scripts/uninstall.ps1` complete the
  workflow; `scripts/test-install.ps1` verifies it in isolation without
  touching the real PATH.
- **Examples and acceptance**: 11 real example projects under `examples/` and a
  13-scenario, 59-check `scripts/acceptance.ps1` suite covering minimal,
  multi-file, library linking, debug, release, custom compiler options, custom
  output, invalid source, invalid manifest, missing library, incremental,
  paths with spaces, and an installed PATH-resolved executable run in Debug
  and Release.
- **Tests and benchmarks**: warning-clean static check, full `nirqoba test`
  suite, 42-check executable smoke suite, isolated 16-check installation test,
  acceptance suite, and a 10-scenario benchmark covering default, Debug, and
  Release profiles.

## Verified results in this release candidate

All results below were produced by the scripts in this repository on the
development machine (Windows x64). See [`testing.md`](testing.md) for details
and [`../architecture/incremental-build.md`](../architecture/incremental-build.md)
for the benchmark table.

- `scripts/acceptance.ps1`: 13 scenarios, 59 checks passed.
- `scripts/test-install.ps1`: 16 checks passed.
- `scripts/smoke.ps1`: 42 checks passed (expects `altair 0.1.39-rc`).
- `scripts/benchmark.ps1`: 10 scenarios passed with correct program output;
  unchanged Debug/Release rebuilds launch zero compilers.
- `nirqoba test` and `scripts/check.ps1`: run through `scripts/test.ps1`.

## Known limitations and blockers

- **Procedural build scripting**: unavailable. The `.altair` grammar is
  declarative only; there is no safe evaluator/sandbox or language surface for
  procedures, conditionals, expressions, or imports. See
  [`../language/scripting.md`](../language/scripting.md).
- **Building library artifacts**: `static-library` and `shared-library` output
  kinds are rejected at planning time (`PLAN004`) because the verified Nirqoba
  1.1 whole-program workflow provides no verified archive-creation path and
  duplicate-`main` object linking fails. Linking external static/import
  libraries works.
- **No library search-directory flag**: Nirqoba 1.1 exposes `--link-lib` and
  `--link-arg` only; pass full/manifest-relative library paths in
  `linker.libraries`.
- **Compiler dependency tracking**: Nirqoba emits no dep-info or import list,
  so incremental builds hash all discovered sources and any discovered source
  edit invalidates the compile task. Language-level import tracking is not
  claimed.
- **Compiler defects**: `NRQ3037` (large-payload enum) and `NRQ3041` (generic
  instantiation limit) remain open; Altair continues to use
  `is Result.Ok/Err` patterns and flat-column storage where required.
- **Platform scope**: Windows x64 only; cross-platform, cross-machine, and
  remote/shared cache builds are not supported.
- **Concurrency/process control**: no parallel task execution, no compiler
  process timeouts or tree kill, and no file locking for concurrent Altair
  processes on one project (Nirqoba stdlib gaps documented in `docs/TODO.md`).
- **Remaining planned commands**: `check`, `test`, `add`, `update`, `tree`, and
  `package` are listed in the README as planned and are not registered.

## Deferred scope

Online/remote dependencies and registries, general or C++ toolchains beyond
external `C`/`Cpp` configuration (which remains validated configuration only),
cross-language ecosystems, remote/distributed cache, parallel builds, and
cross-platform builds are deferred to later phases.

See [`../../docs/TODO.md`](../TODO.md) for the full list of missing Nirqoba
capabilities, recorded defects, and deferred work, and
[`version-history.md`](version-history.md) for milestone history.
