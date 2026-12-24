# CLI Architecture

This document describes the CLI foundation implemented in `src/`. The command
shell is complete and testable, but the build engine, manifest system, and
dependency manager belong to later phases.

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
| `src/cli/parser.nrqba` | Parses the argument vector into `Invocation` variants: `Help`, `Version`, `CommandHelp`, `Run`, or `Failure`. |
| `src/cli/render.nrqba` | Pure text rendering for global help, per-command help, and the version line. |
| `src/cli/dispatch.nrqba` | Maps invocations to `Outcome { exit_code, stream, text }` through `evaluate`, then writes the text and returns the exit code through `execute`. |
| `src/core/command.nrqba` | Single command registry (`CommandId`, `CommandInfo`) shared by parsing and help output. |
| `src/core/config.nrqba` | Program identity and version constants. |
| `src/core/diagnostic.nrqba` | Diagnostic struct, severity, locations, rendering, source context, and exit-code mapping. |
| `src/core/exit_code.nrqba` | Exit-code constants and human-readable descriptions. |
| `src/platform/console.nrqba` | Standard-stream output boundary (`write_stdout`, `write_stderr`), delegated to Nirqoba `io`. |

## Command registry

Commands are declared once in `command.registry()`. Each `CommandInfo` records
its `CommandId`, name, summary, usage line, and whether it is implemented. Both
help rendering and argument parsing read this registry, so advertised commands
and dispatch cannot drift apart.

The initial command surface is `init`, `new`, `build`, and `clean`. All four are
registered with `implemented: false`. When invoked, they emit a structured
`CLI010` diagnostic on stderr and exit with code 3; they never report success.

## Argument handling

- `altair --help` and `altair -h` print global help to stdout and exit 0.
- `altair --version` and `altair -V` print `altair <version>` to stdout and exit 0.
- A registered command prints help with `<command> --help` or `<command> -h`.
- A registered command with no extra arguments is dispatched to its handler.
- No arguments produces `CLI003` (missing command) on stderr, exit 2.
- An unrecognized command produces `CLI001` on stderr, exit 2. Command names are
  case-sensitive and must match exactly.
- An unrecognized option (any token starting with `-` that is not a recognized
  flag) produces `CLI002` on stderr, exit 2.
- Any unexpected trailing argument produces `CLI004` on stderr, exit 2.

## Exit codes

Defined in `src/core/exit_code.nrqba`:

| Code | Constant | Meaning |
|---:|---|---|
| 0 | `SUCCESS` | Command completed successfully. |
| 1 | `FAILURE` | Command failed at runtime (reserved for implemented commands). |
| 2 | `USAGE` | The command line was invalid. |
| 3 | `NOT_IMPLEMENTED` | The command is recognized but has no implementation yet. |
| 70 | `INTERNAL` | Unexpected internal failure, such as a failed output write. |

`diagnostic.exit_code_of(code)` centralizes the code-to-exit mapping used by
dispatch. Unknown codes map to `INTERNAL`.

## Diagnostics

Every user-facing failure is a `Diagnostic` with severity, a stable code, a
message, optional 1-based file/line/column location, and an optional hint.
Rendered form:

```text
error[<code>]: <message>
  hint: <hint>
```

For located diagnostics, `render_with_context` appends the source line and a
caret under the column. Current codes:

| Code | Meaning |
|---|---|
| `CLI001` | Unknown command. |
| `CLI002` | Unknown option. |
| `CLI003` | Missing command. |
| `CLI004` | Unexpected argument. |
| `CLI010` | Recognized command is not implemented yet. |

## Output streams and platform boundary

All stream access is confined to `src/platform/console.nrqba`, which delegates
to Nirqoba 1.1's portable `io.write_stdout` and `io.write_stderr`. No other
module writes directly to standard streams. `dispatch.execute` checks whether a
write succeeded and returns `INTERNAL` (70) instead of exiting successfully when
it fails.

## Out of scope for Phase 1

- `build.altair` grammar, parsing, and validation (Phases 2-3).
- Project creation, initialization, building, cleaning, and artifact handling.
- Dependency resolution, package management, caching, and toolchain execution.

## Planning and execution status

Phases 2-4 added the manifest frontend, semantic model, and a planning-only
build layer (`src/build/`), but the CLI surface is unchanged: `init`, `new`,
`build`, and `clean` still report `CLI010` and exit 3. No `plan` command is
advertised; plans are inspected through `src/build` and `plan_render`. Wiring
build, run, and clean commands to an executor belongs to the execution phase.
