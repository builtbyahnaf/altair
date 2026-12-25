# CLI Architecture

This document describes the CLI implemented in `src/`. Phases 1-4 built the
command shell, manifest frontend, semantic model, and deterministic planner.
Phase 5 wired `build`, `run`, and `clean` to a real sequential executor and the
Nirqoba compiler backend. Phase 6 added incremental execution, rebuild reasons,
the incremental summary line, `build --clean`, and state cleanup. Phase 7
completes the registered command set: `init`, `new`, and `plan` are implemented
alongside `build`, `run`, and `clean`, and the build handlers honor the Phase 7
configuration, profile, module-path, library, and lifecycle rules described
below.

## Startup and execution flow

```text
src/main.nrqba
  env.args()                 read the process argument vector
  cli/parser.parse()         interpret tokens into a typed Invocation
  cli/dispatch.evaluate()    map non-executing invocations to an Outcome (pure)
  cli/dispatch.execute()     execute init/new/build/plan/run/clean or write an Outcome, return exit code
  main returns the code      Nirqoba exits the process with that code
```

`main` performs no parsing or formatting itself. Every decision is delegated to
a single-responsibility module so that it can be tested through `nirqoba test`.

## Module map

| Path | Responsibility |
|---|---|
| `src/main.nrqba` | Entry point: reads `env.args()`, calls parser and dispatch, returns the exit code. |
| `src/cli/parser.nrqba` | Parses the argument vector into `Invocation`: `Help`, `Version`, `CommandHelp`, `Run`, `RunRequest`, or `Failure`. Handles `build`, `plan`, `run`, and `init`/`new` option forms. |
| `src/cli/render.nrqba` | Pure text rendering for global help, per-command help, and the version line. |
| `src/cli/dispatch.nrqba` | Pure `evaluate` for help/version/failures; `execute` runs command handlers through `commands.execute_command` and writes separate stdout/stderr streams. |
| `src/cli/commands.nrqba` | Real `init`, `new`, `build`, `plan`, `run`, and `clean` handlers. They discover and load the project, plan, execute, scaffold, run a verified artifact, or clean a safe output directory, returning `CommandOutcome { exit_code, stdout, stderr }`. |
| `src/core/command.nrqba` | Command registry (`CommandId`, `CommandInfo`) and `CommandRequest` shared by parsing, dispatch, and handlers. Registry lookup uses fixed `command_count()` / `command_at(index)` accessors rather than a generic list to stay within Nirqoba's generic-instantiation budget. |
| `src/core/config.nrqba` | Program identity and version constants. |
| `src/core/diagnostic.nrqba` | Diagnostic struct, severity, locations, rendering, source context, and exit-code mapping. |
| `src/core/exit_code.nrqba` | Exit-code constants and human-readable descriptions. |
| `src/platform/console.nrqba` | Standard-stream output boundary (`write_stdout`, `write_stderr`), delegated to Nirqoba `io`. |
| `src/platform/command.nrqba` | Argument-vector process boundary with optional working directory, environment overrides, separate stdout/stderr capture, and abnormal-exit reporting. |
| `src/build/fingerprint.nrqba` | Deterministic content-based task fingerprints (v2) and source/output hashing helpers. |
| `src/build/build_state.nrqba` | Versioned persistent build state load/save/clean with strict validation and safe recovery. |
| `src/build/executor.nrqba` | Sequential dependency-aware executor over a validated `BuildPlan`, including incremental up-to-date reuse, rebuild reasons, and stale-artifact removal on every failure path. |
| `src/build/output_safety.nrqba` | Lexical output-layout safety checks shared by execution and clean. |
| `src/build/cleaner.nrqba` | Safe removal of the configured output directory. |
| `src/toolchain/nirqoba_backend.nrqba` | Nirqoba source discovery and explicit-argument compiler invocation (compiler options, module paths, link libraries, link args). |

## Command registry

Commands are described once by `command_at(index)` in presentation order:
`init`, `new`, `build`, `plan`, `run`, `clean`. `command_count()` returns 6.
Each `CommandInfo` records its `CommandId`, name, summary, usage line, and
whether it is implemented. Both help rendering and argument parsing read these
accessors, so advertised commands and dispatch cannot drift apart. All six
commands are registered with `implemented = true` and dispatch to real
handlers; `CLI010`/exit code 3 remain defined in the diagnostic layer for
future unimplemented commands, but no registered command emits `CLI010`.

Usage lines:

```text
altair init [--name <name>] [directory]
altair new [--name <name>] <directory>
altair build [--target <name>] [--profile <name>] [--clean] [--dry-run]
altair plan [--target <name>] [--profile <name>]
altair run [--target <name>] [--profile <name>] [-- <args...>]
altair clean
```

## Argument handling

- `altair --help` and `altair -h` print global help to stdout and exit 0.
- `altair --version` and `altair -V` print `altair <version>` to stdout and exit 0.
- A registered command prints help with `<command> --help` or `<command> -h`.
- A registered command with no extra arguments is dispatched to its handler,
  except bare `new`, which goes through the scaffold parser to report the
  missing directory (`CLI007`).
- No arguments produces `CLI003` (missing command) on stderr, exit 2.
- An unrecognized command produces `CLI001` on stderr, exit 2. Command names
  are case-sensitive and must match exactly.
- An unrecognized option or unexpected token produces `CLI002`/`CLI004` on
  stderr, exit 2. Separate `--option=value` spellings are rejected.
- A missing option value (for example `build --target` with no following
  token) produces `CLI005` on stderr, exit 2.
- `build` accepts `--target <name>`, `--profile <name>`, `--clean`, and
  `--dry-run`. `--clean` bypasses prior incremental state for this build.
- `plan` accepts `--target <name>` and `--profile <name>`; `--dry-run` and
  `--clean` are rejected with `CLI004`.
- `run` accepts `--target <name>`, `--profile <name>`, and `-- <args...>`.
  Everything after the first `--` is preserved verbatim as program arguments,
  including option-looking tokens such as `--help`. Without `--`, any trailing
  non-option token is `CLI004`. `--clean` is rejected on `run` with `CLI004`.
- `init` accepts `--name <name>` and an optional directory positional (default:
  the current directory). `new` accepts `--name <name>` and requires exactly one
  directory positional; a missing or empty argument reports `CLI007`. A second
  positional, a non-`--name` option-looking token, or an empty `--name` value
  reports `CLI004`; an empty `--name` value is `CLI007`.
- Repeated `--target`/`--profile` options use the last value.
- `clean` accepts no options and rejects `--clean` with `CLI004`; `--help`
  still prints command help.
- Bare `altair <command>` produces `Invocation.Run(CommandId)`; option-bearing
  or `--`-bearing invocations produce `Invocation.RunRequest(CommandRequest)`.

`CommandRequest` owns the parsed `id`, `target`, `profile`, `clean_build`,
`dry_run`, `name`, `directory`, and a copied `program_args` list. Empty
`target`/`profile` select planner defaults. `default_request(id)` builds the
bare invocation request; `command_request_scaffold(id, name, directory)` carries
scaffolding arguments.

## Pure evaluation vs execution

`dispatch.evaluate` performs no I/O and never executes a command:

- Help, version, and command help return `Outcome` text on stdout.
- `Failure` diagnostics return rendered text on stderr with the mapped exit
  code.
- Implemented commands return `INTERNAL` (70) with
  `command '<name>' requires execution` on stderr, making it explicit that
  evaluation alone is not execution.
- The not-implemented branch (`CLI010`, exit 3) remains for completeness but is
  unreachable through the current registry.

`dispatch.execute` handles `Help`, `Version`, `CommandHelp`, and `Failure`
through `evaluate` and `write_outcome`. For `Run` and `RunRequest`, it builds
or uses the `CommandRequest`, calls `commands.execute_command`, and writes the
returned stdout and stderr separately. A failed stream write returns `INTERNAL`
instead of reporting success.

## Command handlers

The build/plan/run handlers discover the project upward from the current
directory (`find_current_project`), then load and validate `build.altair`
through the same loader as the rest of Altair. Discovery/load failures map to
`CLI006` with a hint; invalid manifests report the manifest diagnostics on
stderr. The scaffold handlers do not require an existing project.

### `init` and `new`

`scaffold_command` handles both commands:

1. Resolve the destination: `init` uses the given directory or the current
   directory and requires it to exist and be a directory; `new` requires the
   destination path not to exist yet.
2. Determine the project name: an explicit `--name` is validated with the
   same project-name rules as a manifest; otherwise the name is derived from
   the directory basename (lowercased, invalid characters folded to hyphens,
   leading separators/digits dropped, trailing separators trimmed) and
   validated.
3. Generate `build.altair` declaring `debug`/`release` profiles and output
   directory `build`, and `src/main.nrqba` printing
   `Hello from <name>!`.
4. Validate the generated manifest with the semantic analyzer before any
   filesystem write; a generated-manifest defect reports `CLI008` and writes
   nothing.
5. Refuse to overwrite an existing `build.altair` or `src/main.nrqba`, or a
   non-directory at `src`.
6. Create directories and write the source then manifest. On a write failure,
   remove files and directories created by this command and report `CLI008`.
7. Print `created project '<name>' in '<path>'` (`new`) or
   `initialized project '<name>' in '<path>'` (`init`), followed by the two
   written paths.

### `plan`

Plans the loaded project with the requested target/profile and renders the
result through `plan_render` to stdout. Performs no filesystem or process work
and writes no state. Planning failures (including `PLAN002` unknown profile,
`PLAN004` non-executable output kind, and `PLAN005` host incompatibility)
report diagnostics on stderr and exit 1.

### `build`

1. Plan the loaded project with the requested target/profile (built-in
   `debug`/`release` profiles apply when not declared; declared profiles take
   precedence).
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
| 1 | `FAILURE` | Command failed at runtime (including build, plan, graph, execution, load, and scaffold failures). |
| 2 | `USAGE` | The command line was invalid. |
| 3 | `NOT_IMPLEMENTED` | Reserved; recognized commands without an implementation would use it (`CLI010`), but all registered commands are implemented. |
| 70 | `INTERNAL` | Unexpected internal failure, such as a failed output write or pure evaluation of an executable command. |

`diagnostic.exit_code_of(code)` centralizes the code-to-exit mapping used by
dispatch. `CLI*` usage codes map to `USAGE`, `CLI010` maps to
`NOT_IMPLEMENTED`, `CLI006`, `CLI008`, `SEM*`, `PARSE*`, `LEX*`, `GRAPH*`,
`PLAN*`, and `EXEC*` map to `FAILURE` (except `EXEC009` non-zero program exits,
where `run` returns the child's exit code), and unknown codes map to `INTERNAL`.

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
| `CLI007` | Missing or empty required argument (`new` directory, empty `--name`/directory). |
| `CLI008` | Scaffold failure (existing destination, overwrite refusal, invalid/underivable name, write failure). |
| `CLI010` | Reserved not-implemented mapping; no command emits it. |
| `LEX*`, `PARSE*` | Manifest lexer/parser diagnostics. |
| `SEM001`-`SEM014` | Manifest semantic diagnostics (`SEM014`: unsupported compiler option). |
| `GRAPH001`-`GRAPH007` | Build graph validation and cycle diagnostics. |
| `PLAN001`-`PLAN005` | Planning input, profile, target, output-kind, and host compatibility diagnostics. |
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
  before compilation on every failure branch, so a failed build cannot leave an
  older artifact that `altair run` might execute.
- A failed or skipped dependency skips every dependent task.
- Output directories must be strict descendants of the project root, and the
  planned artifact must stay inside the output directory. `clean` uses the same
  policy.
- The Nirqoba backend invokes `nirqoba build <sources...> -o <artifact>` with
  verified flags only (`-O0`, `-O2`, `-Os`, `--debug`), appends explicit
  manifest/profile `compiler.options`, forwards each `compiler.module_paths`
  entry as `--module-path <dir>`, each `linker.libraries` entry as
  `--link-lib <lib>`, and each `linker.options` entry as
  `--link-arg <entry>`, and passes an argument vector with no shell. Because
  `nirqoba build` compiles and links in one whole-program step, the plan's
  `link` task verifies the artifact rather than invoking a linker.
- Incremental builds use content-based fingerprints (v2, including module paths
  and libraries) and project-local state under `.altair/`; build-state
  association includes the selected profile. See
  [`incremental-build.md`](incremental-build.md) for the state format, recovery
  rules, invalidation, and verified benchmarks. No remote/shared cache,
  dependency tracking via compiler dep-info, parallel scheduling, procedural
  scripting, library-artifact creation, or external-language compilation is
  part of the current tool.
