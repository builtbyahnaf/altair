# Testing

Altair has three complementary test layers: warning-clean static checking,
in-process Nirqoba test programs, and executable-level CLI smoke tests.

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
| Toolchain compiler probing and version checks | `compiler_test` |
| Build tasks, artifact naming, graph, planner, plan rendering | `task_test`, `task_table_test`, `artifact_test`, `graph_test`, `graph_order_test`, `build_model_test`, `planner_test`, `planner_model_test`, `planner_diagnostics_test`, `plan_render_test` |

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
  dependencies for `semantic-valid.altair`, profiles, explicit targets,
  minimal-project defaults, repeatability, and exact `PLAN001`-`PLAN003`
  locations. Plan rendering tests assert the inspection-only header/footer,
  task fields, planned-only markers, and deterministic output.
- Phase 4 build modules avoid new `List<NewStruct>` instantiations alongside
  the semantic analyzer because of `NRQ3041`; tasks, graph adjacency, and plan
  tasks use flat `string_owned`/`int`/`bool` columns. Tests reconstruct values
  through the public table/graph/plan accessors. Keep this constraint in mind
  when adding planner tests or source modules, and remove the flat-column
  workaround only after `NRQ3041` is verified fixed.

## Executable smoke tests (`scripts/smoke.ps1`)

The smoke script builds `altair.exe` with `nirqoba build` and runs the compiled
executable, checking stdout, stderr, and exit codes:

- `--help`, `-h`, `--version`, `-V` output and exit code 0.
- Per-command help.
- Missing command, unknown command, unknown option, and unexpected arguments
  with exit code 2 and empty stdout.
- Every registered command reporting not implemented on stderr with exit code 3
  and empty stdout.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\smoke.ps1
```

The smoke script remains PowerShell for now. Nirqoba 1.1 provides `process`, and
new executable-level tests can use Altair's own command boundary; migrating the
smoke harness is deferred so it keeps testing the executable independently of
the code it exercises.

## Full suite

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

This runs the static check, then `nirqoba test`, then `scripts/smoke.ps1`,
exiting nonzero if any stage fails.
