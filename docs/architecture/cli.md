# CLI Architecture

This document describes the Phase 01 command-line foundation implemented in
`src/`. The phase is intentionally limited: it establishes a working,
testable CLI shell without the build engine, manifest system, or dependency
manager, which belong to later roadmap phases.

## Startup and execution flow

```text
src/main.nrqba
  env.args()                 read the process argument vector
  cli/parser.parse()         interpret tokens into a typed Invocation
  cli/dispatch.evaluate()    map the Invocation to an Outcome (pure)
  cli/dispatch.execute()     write the Outcome text to its stream, return exit code
  main returns the code      Nirqoba exits the process with that code
```

`main` performs no parsing or formatting itself. Every decision is delegated to
a single-responsibility module so that it can be tested through `nirqoba test`.

## Module map

| Path | Responsibility |
|---|---|
| `src/main.nrqba` | Entry point: reads `env.args()`, calls parser and dispatch, returns the exit code. |
| `src/cli/parser.nrqba` | Parses the argument vector into `Invocation` variants: `Help`, `Version`, `CommandHelp`, `Run`, or `Failure`. Produces structured errors for invalid input. |
| `src/cli/render.nrqba` | Pure text rendering for global help, per-command help, and the version line. |
| `src/cli/dispatch.nrqba` | Maps invocations to `Outcome { exit_code, stream, text }` through `evaluate`, then writes the text and returns the exit code through `execute`. |
| `src/core/command.nrqba` | Single command registry (`CommandId`, `CommandInfo`) shared by parsing and help output. |
| `src/core/config.nrqba` | Program identity and version constants. |
| `src/core/diagnostic.nrqba` | Diagnostic struct, diagnostic codes, and stderr text rendering. |
| `src/core/exit_code.nrqba` | Exit-code constants and human-readable descriptions. |
| `src/platform/console.nrqba` | Isolated standard-stream output boundary (`write_stdout`, `write_stderr`). |

## Command registry

Commands are declared once in `command.registry()`. Each `CommandInfo` records
its `CommandId`, name, summary, usage line, and whether it is implemented. Both
help rendering and argument parsing read this registry, so advertised commands
and dispatch cannot drift apart.

The initial command surface is `init`, `new`, `build`, and `clean`. All four are
registered with `implemented: false`. When invoked, they emit a structured
`CLI010` diagnostic on stderr and exit with code 3; they never report success.

To add a command in a later phase:

1. Add a variant to `CommandId`.
2. Add its `CommandInfo` entry to `command.registry()` with an accurate
   `implemented` flag and usage line.
3. Extend dispatch with the real handler and only mark it implemented after the
   behavior and tests exist.

## Argument handling

- `altair --help` and `altair -h` print global help to stdout and exit 0.
- `altair --version` and `altair -V` print `altair <version>` to stdout and exit 0.
- A registered command prints help with `<command> --help` or `<command> -h`.
- A registered command with no extra arguments is dispatched to its handler.
- No arguments produces `CLI003` (missing command) on stderr, exit 2.
- An unrecognized command produces `CLI001` on stderr, exit 2. Command names are
  case-sensitive.
- An unrecognized option (any token starting with `-` that is not a recognized
  flag) produces `CLI002` on stderr, exit 2.
- Any unexpected trailing argument produces `CLI004` on stderr, exit 2.

Exit codes and error output are defined below.

## Exit codes

Defined in `src/core/exit_code.nrqba`:

| Code | Constant | Meaning |
|---:|---|---|
| 0 | `SUCCESS` | Command completed successfully. |
| 1 | `FAILURE` | Command failed at runtime (reserved for implemented commands). |
| 2 | `USAGE` | The command line was invalid. |
| 3 | `NOT_IMPLEMENTED` | The command is recognized but has no implementation yet. |
| 70 | `INTERNAL` | Unexpected internal failure, such as a failed output write. |

The `INTERNAL` value 70 also matches the exit status used by the Nirqoba runtime
for fatal runtime failures.

## Diagnostics

Every user-facing failure is a `Diagnostic` with a stable code, message, and
optional hint. Diagnostics are written to stderr as:

```text
error[<code>]: <message>
  hint: <hint>
```

The hint line is omitted when the hint is empty. Current codes:

| Code | Meaning |
|---|---|
| `CLI001` | Unknown command. |
| `CLI002` | Unknown option. |
| `CLI003` | Missing command. |
| `CLI004` | Unexpected argument. |
| `CLI010` | Recognized command is not implemented yet. |

Diagnostic text is rendered without a trailing newline by
`diagnostic.render`; dispatch appends the newline when writing the stream.

## Output streams and platform boundary

Nirqoba 1.0-stable exposes stdout only through the `print` builtin and provides
no standard-library stderr writer. Altair therefore confines all stream access
to `src/platform/console.nrqba`, which currently implements `write_stdout` and
`write_stderr` with documented Win32 calls (`GetStdHandle` and `WriteFile`).

This is a real Windows integration, not a mock, and it is isolated so that no
other module depends on the Win32 API. The missing portable Nirqoba standard
library facility is tracked in root `TODO.md`; once available, only
`src/platform/console.nrqba` changes. Because of this integration, Windows x64
is the only verified build target at present.

`dispatch.execute` checks whether the stream write succeeded. If it fails, the
process returns `INTERNAL` (70) rather than exiting successfully.

## Out of scope for Phase 01

- `altair.toml` manifest format, parsing, and validation.
- Project creation, initialization, building, cleaning, and artifact handling.
- Dependency resolution, package management, caching, and toolchain execution.
- Structured or JSON diagnostic output and source-location diagnostics.
