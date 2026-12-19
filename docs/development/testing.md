# Testing

Altair has two complementary test layers: in-process Nirqoba test programs and
executable-level CLI smoke tests.

## In-process tests (`nirqoba test`)

Each file under `tests/` is a standalone Nirqoba program with an `int function
main()`. It imports the implementation modules from `../src/` and returns `0`
when every assertion passes or `1` after printing `FAIL:` lines. `nirqoba test`
builds and runs every file in `tests/` and fails the suite if any program exits
nonzero.

Run them with:

```powershell
nirqoba test
```

Current test programs:

| File | Coverage |
|---|---|
| `tests/config_test.nrqba` | Program identity and version constants. |
| `tests/exit_code_test.nrqba` | Exit-code values, distinctness, and descriptions. |
| `tests/diagnostic_test.nrqba` | Diagnostic codes and rendering with and without hints. |
| `tests/command_registry_test.nrqba` | Registry contents, ordering, uniqueness, and unimplemented status. |
| `tests/parser_test.nrqba` | Argument parsing, help/version flags, command dispatch selection, and error codes. |
| `tests/render_test.nrqba` | Help screens, command help, and version line formatting. |
| `tests/dispatch_test.nrqba` | Mapping invocations to exit codes, output streams, and exact messages. |

Test conventions:

- Report failures with `FAIL: <description>` and return exit code 1 so
  `nirqoba test` detects the failure.
- Assert actual behavior and exact output, not just that a call returns.
- Keep tests deterministic and self-contained; do not rely on files outside the
  repository.

## Executable smoke tests (`scripts/smoke.ps1`)

The smoke script builds `altair.exe` with `nirqoba build` and runs the compiled
executable, checking stdout, stderr, and exit codes for the initial CLI
surface. It covers:

- `--help`, `-h`, `--version`, `-V` output and exit code 0.
- Per-command help (`build --help`).
- Missing command, unknown command, unknown option, and unexpected arguments
  with exit code 2 and empty stdout.
- Every registered command reporting not implemented on stderr with exit code 3
  and empty stdout.

Run it directly:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\smoke.ps1
```

The smoke script requires PowerShell because Nirqoba 1.0-stable does not ship a
`process` module for spawning the compiled executable from an in-language test.
This missing capability and the planned migration to Nirqoba tests are recorded
in root `TODO.md`.

## Full suite

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

This runs `nirqoba test` first and then `scripts/smoke.ps1`, exiting nonzero if
either suite fails.
