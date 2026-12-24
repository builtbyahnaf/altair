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
| Project layout, discovery, identity, sources, manifest, inspection | `layout_test`, `discovery_test`, `identity_test`, `sources_test`, `manifest_test`, `inspect_test` |
| Platform console, host target, command boundary | `console_test`, `host_test`, `command_run_test` |
| Toolchain compiler probing and version checks | `compiler_test` |

Test conventions:

- Report failures with `FAIL: <description>` and return exit code 1.
- Assert actual behavior and exact output, not just that a call returns.
- Keep tests deterministic and self-contained; filesystem tests use temporary
  directories created and removed by the test.
- Never treat a compile-only check as proof of behavior.
- Frontend syntax fixtures live in `tests/fixtures/altair/`; `frontend_test`
  loads `valid-project.altair`, `invalid-syntax.altair`, and `recovery.altair`
  and asserts exact AST shapes, canonical renderings, and diagnostic codes and
  locations.
- `tests/parser_test.nrqba` covers the CLI argument parser; `.altair` parsing
  is covered by `tests/language_parser_test.nrqba`.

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
