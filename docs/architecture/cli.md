# CLI Architecture

This document describes the CLI implemented in `src/`. Phases 1-4 built the
command shell, manifest frontend, semantic model, and deterministic planner.
Phase 5 wires `build`, `run`, and `clean` to a real sequential executor and the
Nirqoba compiler backend. Phase 6 adds incremental execution, rebuild reasons,
the incremental summary line, `build --clean`, and state cleanup. `init` and
`new` remain registered but unimplemented and report `CLI010` with exit code
3.

## Startup and execution flow

```text
src/main.nrqba
  env.args()                 read the process argument vector
  cli/parser.parse()         interpret tokens into a typed Invocation
  cli/dispatch.evaluate()    map non-executing invocations to an Outcome (pure)
  cli/dispatch.execute()     execute build/run/clean or write an Outcome, return exit code
  main returns the code      Nirqoba exits the process with that code
```

`main` performs no parsing or formatting itself. Every decision is delegated to
a single-responsibility module so that it can be tested through `nirqoba test`.

## Module map

| Path | Responsibility |
|---|---|
| `src/main.nrqba` | Entry point: reads `env.args()`, calls parser and dispatch, returns the exit code. |
| `src/cli/parser.nrqba` | Parses the argument vector into `Invocation`: `Help`, `Version`, `CommandHelp`, `Run`, `RunRequest`, or `Failure`. |
| `src/cli/render.nrqba` | Pure text rendering for global help, per-command help, and the version line. |
| `src/cli/dispatch.nrqba` | Pure `evaluate` for help/version/failures; `execute` runs command handlers through `commands.execute_command` and writes separate stdout/stderr streams. |
| `src/cli/commands.nrqba` | Real `build`, `run`, and `clean` handlers. They discover and load the project, plan, execute, run a verified artifact, or clean a safe output directory, returning `CommandOutcome { exit_code, stdout, stderr }`. |
| `src/core/command.nrqba` | Command registry (`CommandId`, `CommandInfo`) and `CommandRequest` shared by parsing, dispatch, and handlers. Registry lookup uses fixed `command_count()` / `command_at(index)` accessors rather than a generic list to stay within Nirqoba's generic-instantiation budget. |
| `src/core/config.nrqba` | Program identity and version constants. |
| `src/core/diagnostic.nrqba` | Diagnostic struct, severity, locations, rendering, source context, and exit-code mapping. |
| `src/core/exit_code.nrqba` | Exit-code constants and human-readable descriptions. |
| `src/platform/console.nrqba` | Standard-stream output boundary (`write_stdout`, `write_stderr`), delegated to Nirqoba `io`. |
| `src/platform/command.nrqba` | Argument-vector process boundary with optional working directory, environment overrides, separate stdout/stderr capture, and abnormal-exit reporting. |
| `src/build/fingerprint.nrqba` | Deterministic content-based task fingerprints and source/output hashing helpers. |
| `src/build/build_state.nrqba` | Versioned persistent build state load/save/clean with strict validation and safe recovery. |
| `src/build/executor.nrqba` | Sequential dependency-aware executor over a validated `BuildPlan`, including incremental up-to-date reuse and rebuild reasons. |
| `src/build/output_safety.nrqba` | Lexical output-layout safety checks shared by execution and clean. |
| `src/build/cleaner.nrqba` | Safe removal of the configured output directory. |
| `src/toolchain/nirqoba_backend.nrqba` | Nirqoba source discovery and explicit-argument compiler invocation. |

## Command registry

Commands are described once by `command_at(index)` in presentation order:
`init`, `new`, `build`, `run`, `clean`. `command_count()` returns 5. Each
`CommandInfo` records its `CommandId`, name, summary, usage line, and whether
it is implemented. Both help rendering and argument parsing read these
accessors, so advertised commands and dispatch cannot drift apart.

- `init` and `new` are registered with `implemented = false`; invoking either
  emits `CLI010` on stderr and exits with code 3.
- `build`, `run`, and `clean` are registered with `implemented = true` and
  dispatch to real handlers.

Usage lines:

```text
altair build [--target <name>] [--profile <name>] [--clean] [--dry-run]
altair run [--target <name>] [--profile <name>] [-- <args...>]
altair clean
```

## Argument handling

- `altair --help` and `altair -h` print global help to stdout and exit 0.
- `altair --version` and `altair -V` print `altair <version>` to stdout and exit 0.
- A registered command prints help with `<command> --help` or `<command> -h`.
- A registered command with no extra arguments is dispatched to its handler.
- No arguments produces `CLI003` (missing command) on stderr, exit 2.
- An unrecognized command produces `CLI001` on stderr, exit 2. Command names
  are case-sensitive and must match exactly.
- An unrecognized option or unexpected token produces `CLI002`/`CLI004` on
  stderr, exit 2. Separate `--option=value` spellings are rejected.
- A missing option value (for example `build --target` with no following
  token) produces `CLI005` on stderr, exit 2.
- `build` accepts `--target <name>`, `--profile <name>`, `--clean`, and
  `--dry-run`. `--clean` bypasses prior incremental state for this build.
- `run` accepts `--target <name>`, `--profile <name>`, and `-- <args...>`.
  Everything after the first `--` is preserved verbatim as program arguments,
  including option-looking tokens such as `--help`. Without `--`, any trailing
  non-option token is `CLI004`. `--clean` is rejected on `run` with `CLI004`.
- Repeated `--target`/`--profile` options use the last value.
- `clean` accepts no options and rejects `--clean` with `CLI004`; `--help`
  still prints command help.
- Bare `altair <command>` produces `Invocation.Run(CommandId)`; option-bearing
  or `--`-bearing invocations produce `Invocation.RunRequest(CommandRequest)`.

`CommandRequest` owns the parsed `id`, `target`, `profile`, `clean_build`,
`dry_run`, and a copied `program_args` list. Empty `target`/`profile` select
planner defaults. `default_request(id)` builds the bare invocation request.

## Pure evaluation vs execution

`dispatch.evaluate` performs no I/O and never executes a command:

- Help, version, and command help return `Outcome` text on stdout.
- `Failure` diagnostics return rendered text on stderr with the mapped exit
  code.
- Implemented commands return `INTERNAL` (70) with
  `command '<name>' requires execution` on stderr, making it explicit that
  evaluation alone is not execution.
- Unimplemented commands return `CLI010` with exit code 3.

`dispatch.execute` handles `Help`, `Version`, `CommandHelp`, and `Failure`
through `evaluate` and `write_outcome`. For `Run` and `RunRequest`, it builds
or uses the `CommandRequest`, calls `commands.execute_command`, and writes the
returned stdout and stderr separately. A failed stream write returns `INTERNAL`
instead of reporting success.

## Command handlers

All three implemented commands discover the project upward from the current
directory (`find_current_project`), then load and validate `build.altair`
through the same loader as the rest of Altair. Discovery/load failures map to
`CLI006` with a hint; invalid manifests report the manifest diagnostics on
stderr.

### `build`

1. Plan the loaded project with the requested target/profile.
2. If `--dry-run`, render the plan through `plan_render` to stdout and perform
   no filesystem or process work.
3. Otherwise execute the plan through `execute_plan_incremental`; up-to-date
   tasks are skipped only when their fingerprint matches a prior successful
   state record and their outputs verify by size and SHA-256.
4. Write captured compiler output, then one `task <id>: <state>` line per task
   (with ` - <message>` when present and ` (rebuild reason: <reason>)` when the
   task was rebuilt), an
   `incremental summary: executed <X>, up-to-date <Y>, skipped <Z>, compiler launches <N>`
   line, and `build succeeded` or `build failed` to stdout. Execution
   diagnostics go to stderr. `executed` counts succeeded plus failed tasks.
5. A successful build must report a present, valid artifact; otherwise it fails
   with `EXEC008`. A state-save failure fails the build with `EXEC010`.

### `run`

`run` performs the same planning and incremental execution (without printing
the incremental summary line), then, only after the artifact is verified,
executes the artifact from the project root with the exact program arguments
after `--`. Program stdout/stderr are appended to the corresponding streams. A
non-zero program exit code becomes the command's exit code and reports
`EXEC009`; abnormal termination reports `EXEC009` with `FAILURE`; a startup
failure reports `EXEC006`.

### `clean`

`clean` removes the configured output directory only after the output-safety
policy accepts it as a strict descendant of the project root, then removes
Altair's build state files while preserving unrelated data:

- Unsafe output paths (project root, parent, unrelated absolute path) are
  refused with `EXEC002`.
- A non-directory at the output path reports `EXEC003`.
- Removal failure reports `EXEC003`.
- A missing output directory is a successful no-op for the output step.
- Success prints `removed output directory '<dir>'` or
  `nothing to clean: output directory '<dir>' does not exist`.
- State cleanup removes `.altair/build-state.txt` and its temp sibling, then
  removes `.altair` only if it is empty; unrelated files in `.altair` and
  elsewhere are preserved. It prints `removed build state` when state files
  were present and omits the line when there was nothing to remove.
- A state cleanup failure reports `EXEC003`-class filesystem failure.

## Exit codes

Defined in `src/core/exit_code.nrqba`:

| Code | Constant | Meaning |
|---:|---|---|
| 0 | `SUCCESS` | Command completed successfully. |
| 1 | `FAILURE` | Command failed at runtime (including build, plan, graph, execution, and load failures). |
| 2 | `USAGE` | The command line was invalid. |
| 3 | `NOT_IMPLEMENTED` | The command is recognized but has no implementation yet (`init`, `new`). |
| 70 | `INTERNAL` | Unexpected internal failure, such as a failed output write or pure evaluation of an executable command. |

`diagnostic.exit_code_of(code)` centralizes the code-to-exit mapping used by
dispatch. `CLI*` usage codes map to `USAGE`, `CLI010` maps to
`NOT_IMPLEMENTED`, `CLI006`, `SEM*`, `PARSE*`, `LEX*`, `GRAPH*`, `PLAN*`, and
`EXEC*` map to `FAILURE` (except `EXEC009` non-zero program exits, where `run`
returns the child's exit code), and unknown codes map to `INTERNAL`.

## Diagnostics

Every user-facing failure is a `Diagnostic` with severity, a stable code, a
message, optional 1-based file/line/column location, and an optional hint.
Rendered form:

```text
error[<code>]: <message>
  hint: <hint>
```

For located diagnostics, `render_with_context` appends the source line and a
caret under the column. Current code families:

| Code | Meaning |
|---|---|
| `CLI001` | Unknown command. |
| `CLI002` | Unknown option. |
| `CLI003` | Missing command. |
| `CLI004` | Unexpected argument. |
| `CLI005` | Missing option value. |
| `CLI006` | Project discovery or manifest load failure. |
| `CLI010` | Recognized command is not implemented yet. |
| `LEX*`, `PARSE*` | Manifest lexer/parser diagnostics. |
| `SEM001`-`SEM013` | Manifest semantic diagnostics. |
| `GRAPH001`-`GRAPH007` | Build graph validation and cycle diagnostics. |
| `PLAN001`-`PLAN003` | Planning input, profile, and target diagnostics. |
| `EXEC001` | Task kind is not supported by the executor. |
| `EXEC002` | Invalid execution configuration or unsafe output layout. |
| `EXEC003` | Filesystem failure during execution or cleaning. |
| `EXEC004` | Source discovery failed. |
| `EXEC005` | No sources matched the configured patterns. |
| `EXEC006` | Process could not be started. |
| `EXEC007` | Compiler invocation failed or reported an error exit. |
| `EXEC008` | Expected artifact is missing or invalid after success. |
| `EXEC009` | Executed program failed or terminated abnormally. |
| `EXEC010` | Incremental build state could not be saved. |

## Output streams and platform boundary

All stream access is confined to `src/platform/console.nrqba`, which delegates
to Nirqoba 1.1's portable `io.write_stdout` and `io.write_stderr`. No other
module writes directly to standard streams. `dispatch.execute` checks whether
writes succeeded and returns `INTERNAL` (70) instead of exiting successfully
when they fail. Command handlers return text rather than printing so compiler
and program output can be captured verbatim and routed to the correct stream.

## Execution model and safety boundaries

- Execution is sequential in deterministic plan order; every prerequisite
  reaches a terminal state before dependents run.
- Preflight rejects unsupported task kinds (`EXEC001`) and unsafe output
  layouts (`EXEC002`) before any filesystem or process side effect. All tasks
  remain pending after a preflight failure.
- The output directory is created safely and any stale artifact is removed
  before compilation, so a failed build cannot leave an older artifact looking
  fresh.
- A failed or skipped dependency skips every dependent task.
- Output directories must be strict descendants of the project root, and the
  planned artifact must stay inside the output directory. `clean` uses the same
  policy.
- The Nirqoba backend invokes `nirqoba build <sources...> -o <artifact>` with
  verified options only (`-O0`, `-O2`, `-Os`, `--debug`), appends explicit
  manifest `compiler.options`, and passes an argument vector with no shell.
  Because `nirqoba build` compiles and links in one whole-program step, the
  plan's `link` task verifies the artifact rather than invoking a linker.
- Incremental builds use content-based fingerprints and project-local state
  under `.altair/`; see [`incremental-build.md`](incremental-build.md) for the
  state format, recovery rules, invalidation, and verified benchmarks. No
  remote/shared cache, dependency tracking via compiler dep-info, parallel
  scheduling, scripting, or external-language compilation is part of this
  phase.
