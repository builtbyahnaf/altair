# Testing

Altair has layered test coverage: warning-clean static checking, in-process
Nirqoba test programs, executable-level CLI smoke tests, the acceptance suite
against real example projects, isolated Windows install/PATH tests, and the
incremental benchmark.

## Static check

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check.ps1
```

Runs `nirqoba check --warnings=all --warning-confirm=never`. Redundant imports,
unnecessary qualification, and other canonical-style warnings fail the check.

## In-process tests (`nirqoba test`)

Each file under `tests/` is a standalone Nirqoba program with an
`int function main()`. It imports implementation modules from `../src/` and
returns `0` when every assertion passes or `1` after printing `FAIL:` lines.
`nirqoba test` builds and runs every file in `tests/`.

```powershell
nirqoba test
```

Coverage areas:

| Area | Files |
|---|---|
| Core configuration, exit codes, diagnostics | `config_test`, `exit_code_test`, `diagnostic_test`, `version_test` |
| CLI registry, parsing, rendering, dispatch | `command_registry_test`, `parser_test`, `render_test`, `dispatch_test` |
| Language source primitives | `source_test`, `source_file_test` |
| `.altair` tokens, lexer, diagnostics | `token_test`, `lexer_test`, `frontend_diagnostics_test` |
| `.altair` AST, renderer, parser, frontend | `ast_test`, `ast_render_test`, `language_parser_test`, `frontend_test` |
| Project layout, discovery, identity, sources, manifest, inspection | `layout_test`, `discovery_test`, `identity_test`, `sources_test`, `manifest_test`, `manifest_text_test`, `inspect_test` |
| Manifest paths, project model, semantic validation, loader | `paths_test`, `model_test`, `semantic_diagnostics_test`, `semantic_metadata_test`, `semantic_author_test`, `semantic_paths_test`, `semantic_tool_options_test`, `semantic_output_test`, `semantic_profiles_test`, `semantic_dependencies_test`, `semantic_external_test`, `semantic_source_test`, `semantic_fixture_test`, `loader_test` |
| Platform console, host target, command boundary | `console_test`, `host_test`, `command_run_test` |
| Toolchain compiler probing, Nirqoba backend, version checks | `compiler_test`, `nirqoba_backend_test` |
| Build tasks, artifact naming, graph, planner, plan rendering | `task_test`, `task_table_test`, `artifact_test`, `graph_test`, `graph_order_test`, `build_model_test`, `planner_test`, `planner_model_test`, `planner_diagnostics_test`, `plan_render_test` |
| Execution, diagnostics, output safety, cleaning | `executor_test`, `execution_diagnostics_test`, `output_safety_test`, `cleaner_test` |
| Incremental builds: fingerprints, persistent state, real-compiler scenarios | `fingerprint_test`, `build_state_test`, `incremental_test` |
| Phase 7 configuration, profiles, CLI scaffolding, backend forwarding | `semantic_tool_options_test`, `semantic_output_test`, `semantic_profiles_test`, `planner_model_test`, `planner_diagnostics_test` (built-in profiles, module paths, libraries, host checks), `nirqoba_backend_test` (`--module-path`, `--link-lib`, `--link-arg`), `dispatch_test` (`plan`, `init`, `new`, profile selection) |

Test conventions:

- Report failures with `FAIL: <description>` and return exit code 1.
- Assert actual behavior and exact output, not just that a call returns.
- Keep tests deterministic and self-contained; filesystem tests use temporary
  directories created and removed by the test.
- Never treat a compile-only check as proof of behavior.
- `lexer_test` and `language_parser_test` also exercise large generated inputs
  (2,000 lexer lines and 1,000 declarations) and exact nesting boundaries:
  63 nested blocks or arrays parse, while the 64th reports `PARSE008` at the
  offending delimiter.
- Fixtures live in `tests/fixtures/altair/`; `frontend_test` loads the syntax
  fixtures `valid-project.altair`, `invalid-syntax.altair`, and `recovery.altair`
  and asserts exact AST shapes, canonical renderings, and diagnostic codes and
  locations. `valid-project.altair` is a grammar exercise, not a complete
  semantic manifest.
- `semantic_fixture_test` loads `semantic-minimal.altair` (defaults and
  location-absent optional components), `semantic-valid.altair` (zero
  diagnostics, fully populated model, and component source locations), and
  `semantic-invalid.altair` (exact sorted `SEM*` diagnostics and preserved
  partial model fields).
- `paths_test` and `semantic_paths_test` cover relative and absolute resolution,
  spaces, mixed platform separators, normalization, existence separation, and
  equivalence of reordered manifests with different path spellings.
- `loader_test` exercises `loader.load_project` against temporary projects;
  manifest fingerprinting is not part of the loader pipeline yet because of
  `NRQ3041`, and `manifest_text_test`/`manifest_test` separately cover verbatim
  reading and SHA-256 fingerprinting. Its `Result<LoadedProject,
  ProjectLoadError>` checks use `is Result.Ok(...)`/`is Result.Err(...)`
  pattern tests instead of `match` because of the `NRQ3037` large-payload enum
  defect recorded in `docs/TODO.md` §5.8; restore direct `match` arms once that
  compiler defect is fixed and verified.
- `tests/parser_test.nrqba` covers the CLI argument parser; `.altair` parsing
  is covered by `tests/language_parser_test.nrqba`.
- Build graph tests cover duplicate/missing/self/cycle edges and exact
  `GRAPH001`-`GRAPH007` diagnostics, sorted node rows, deterministic ordering,
  and flat adjacency consistency. Planner tests cover the full ordering and
  dependencies for `semantic-valid.altair`, declared and built-in profiles,
  explicit targets, minimal-project defaults, repeatability, and exact
  `PLAN001`-`PLAN005` locations (unknown profile hints, non-executable output
  kinds, host-incompatible platforms/architectures). Plan rendering tests
  assert the inspection-only header/footer, task fields, planned-only markers,
  and deterministic output.
- Phase 4/5 build modules avoid new `List<NewStruct>` instantiations alongside
  the semantic analyzer because of `NRQ3041`; tasks, graph adjacency, plan
  tasks, and executor task states use flat `string_owned`/`int`/`bool` columns.
  Tests reconstruct values through the public table/graph/plan/execution
  accessors. The CLI command registry uses fixed `command_count()` /
  `command_at()` lookup and AST kind columns are stored as `List<int32>` to
  stay within the generic instantiation budget. Keep this constraint in mind
  when adding source modules or tests, and remove flat-column workarounds only
  after `NRQ3041` is verified fixed.
- Executor tests cover successful execution, stale-artifact removal on compile
  failure, failure propagation and skipped dependents, empty source discovery
  (`EXEC005`), and preflight rejection of unsupported external-language tasks
  (`EXEC001`) with no filesystem side effects. Backend, cleaner, output-safety,
  and execution-diagnostic tests pin argument construction, source discovery,
  clean safety, and exact diagnostic codes.
- CLI parser/dispatch/render tests cover all six commands
  (`init`, `new`, `build`, `plan`, `run`, `clean`), `--target`, `--profile`,
  `--dry-run`, `build --clean` (and `CLI004` rejection on `run`/`clean`, and on
  `plan`'s inspection-only `--dry-run`/`--clean`), `-- <args...>` verbatim
  forwarding, `CLI005` missing values, `CLI007` missing scaffold arguments,
  `CLI008` scaffold failures, implemented-status help text, and the
  pure-evaluation "requires execution" outcomes. `NRQ3037` still requires
  `is Result.Ok(...)` / `is Result.Err(...)` checks instead of `match` on large
  `Result` payloads in command and loader code.
- Phase 6 incremental tests:
  - `fingerprint_test` covers canonical length-prefixed serialization, field
    and list boundary collision resistance, missing-vs-empty distinction,
    domain separation, file content identities, and hex digest validation.
  - `build_state_test` covers save/load round-trips with escaping, malformed/
    outdated/association-mismatch/unreadable recovery, duplicate task
    rejection, temp-file replacement, orphan handling, and state cleanup that
    preserves unrelated `.altair` files.
  - `incremental_test` drives a real multi-module Nirqoba project through the
    actual compiler across scenarios A–Q: first build; unchanged rebuild;
    single-file and multi-file changes; rename and deletion; failed compile
    after success (artifact removed, failure recorded); recovery after a failed
    record; missing and same-size-corrupted artifact detection; malformed,
    outdated, and missing state with leftover temp files; debug/release profile
    association and reuse; manifest compiler option changes; project/target
    rename; clean preserving sources and unrelated data; incremental rebuild
    after clean; `clean_build` option; and unchanged reuse after clean. It
    asserts exact state counts, up-to-date behavior, and program output, and
    tracks real compiler launches.
  - The main CLI graph avoids new `List<NewStruct>` instantiations (NRQ3041);
    fingerprint context, state records, and execution columns use flat owned
    lists, and `is Result.Ok/Err` patterns remain in effect (NRQ3037).

## Executable smoke tests (`scripts/smoke.ps1`)

The smoke script builds `altair.exe` with `nirqoba build` and runs the compiled
executable, checking stdout, stderr, and exit codes across 42 checks:

- `--help`, `-h`, `--version`, `-V` output and exit code 0, with version
  `altair 0.1.39-rc` matching `Nirqoba.toml`.
- Global and per-command help listing all six implemented commands.
- Missing command, unknown command, unknown option, unexpected arguments, and
  missing option values with exit code 2 and empty stdout.
- `init` and `new` scaffolding: created manifest and `src/main.nrqba`, derived
  and explicit names, overwrite refusal, invalid-name diagnostics (`CLI007`,
  `CLI008`), and `plan --profile` behavior including unknown-profile `PLAN002`.
- Real Nirqoba fixture projects under a temporary directory (UTF-8 without
  BOM): `build --dry-run` without outputs; `build` producing and verifying
  `out/<name>.exe` with the incremental summary and `.altair/build-state.txt`;
  unchanged rebuild reporting all tasks up-to-date with zero compiler launches;
  changed source rebuilding dependents with a rebuild reason; `build --clean`;
  missing artifact rebuild; malformed state replaced with a valid version
  header; `--clean` rejected on `run` and `clean`; `run -- one two --help`
  forwarding arguments and preserving streams; compile failure removing a stale
  artifact and reporting `EXEC007`; non-zero program exit code propagation with
  `EXEC009`; `clean` removing the output directory and state while preserving
  sources and unrelated files (including inside `.altair`); no-op clean without
  a state-removal line; `CLI006` outside a project; invalid manifest
  diagnostics; and refusal to clean an unsafe output directory.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\smoke.ps1
```

The smoke script remains PowerShell for now. Nirqoba 1.1 provides `process`, and
new executable-level tests can use Altair's own command boundary; migrating the
smoke harness is deferred so it keeps testing the executable independently of
the code it exercises.

## Acceptance suite (`scripts/acceptance.ps1`)

Copies the 11 committed projects under `examples/` to a temporary directory
(never building inside the repository), generates path-with-spaces and
installed-PATH scenarios, and asserts real stdout, artifacts, and diagnostics
across 13 scenarios and 59 checks:

| Scenario | What it verifies |
|---|---|
| minimal | `build` and `run` on the smallest project |
| multi-file | Additional source files and module imports |
| library-linking | `linker.libraries` / `linker.options` forwarding |
| debug / release | Default and selected profiles with verified program output |
| custom-compiler-options | Validated self-contained compiler flags |
| custom-output | `output.directory` and `output.filename` |
| invalid-source | Compile failure removes a stale artifact and `run` refuses it |
| invalid-manifest | Semantic diagnostics and nonzero exit with no artifact |
| missing-library | Missing-link-library diagnostic surfaces failure correctly |
| incremental | Unchanged rebuild (zero compiler launches) and changed rebuild |
| spaces in path | Build, run, and clean under a directory with spaces |
| installed PATH | Packaged executable invoked as `altair` in Debug and Release |

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\acceptance.ps1
```

## Windows distribution and install tests

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test-install.ps1
```

`package.ps1` builds the standalone executable through `scripts/build.ps1`,
copies `altair.exe`, `README.md`, and `LICENSE` into `dist/`, writes
`dist/SHA256SUMS.txt`, and verifies `--version` against `Nirqoba.toml`.
`test-install.ps1` exercises `install.ps1`, `verify-install.ps1`, PATH
resolution, and `uninstall.ps1` in an isolated temporary directory whose path
contains spaces, using `-NoPath` and a process-local `$env:Path` restored in
`finally`; it never modifies the real system PATH. See
[`../guides/windows-installation.md`](../guides/windows-installation.md) for
the production installation workflow.

## Incremental benchmark (`scripts/benchmark.ps1`)

Builds `altair.exe`, creates a temporary real multi-module Nirqoba project
(`alpha`, `beta`, `main`) that declares `debug` and `release` profiles, and
measures ten scenarios: initial/unchanged default builds, initial/unchanged
Debug builds, initial/unchanged Release builds, single-file change,
multi-dependent change, `build --clean --profile release`, and clean `build`
followed by a Release build. Each scenario records elapsed wall-clock time,
executed/up-to-date/skipped counts, compiler launches, and verifies the
resulting program output. Recorded results and interpretation are in
[`../architecture/incremental-build.md`](../architecture/incremental-build.md).

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\benchmark.ps1
```

## Full suite

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

This runs the static check, then `nirqoba test`, then `scripts/smoke.ps1`,
exiting nonzero if any stage fails. The acceptance, install, and benchmark
scripts are separate entries because they build real projects or measure
timings.
