# Altair CLI Reference

This page documents the command-line interface of `altair 0.1.39-rc` for
Nirqoba projects on Windows x64. Run `altair --help` or
`altair <command> --help` for the text produced by the executable itself.

## Global options

| Invocation | Behavior |
|---|---|
| `altair --help`, `altair -h` | Print global help to stdout and exit 0. Extra arguments report `CLI004`. |
| `altair --version`, `altair -V` | Print `altair <version>` to stdout and exit 0. |
| `altair <command> --help`, `altair <command> -h` | Print help for that command and exit 0. |
| `altair` (no arguments) | Report `CLI003` on stderr and exit 2. |

Command and option names are case-sensitive. Option values must be separate
tokens (`--profile release`); `--option=value` is rejected. When `--target` or
`--profile` is repeated, the last value wins.

## Commands

The registry is ordered `init`, `new`, `build`, `plan`, `run`, `clean`; all six
commands are implemented.

### `altair init [--name <name>] [directory]`

Initializes an Altair project in an existing directory. If `directory` is
omitted, the current directory is used.

- Writes `build.altair` and `src/main.nrqba`.
- The manifest declares `debug` and `release` profiles and an output directory
  of `build`; the source prints `Hello from <name>!`.
- Without `--name`, the project name is derived from the directory basename
  (lowercased, invalid characters folded to hyphens). An explicit `--name` must
  satisfy project-name rules.
- Refuses to overwrite an existing `build.altair` or `src/main.nrqba`, and
  validates the generated manifest before writing anything.
- A partial write failure removes files and directories created by the command
  and reports `CLI008`.
- Prints `initialized project '<name>' in '<absolute path>'` followed by the
  two written paths.

### `altair new [--name <name>] <directory>`

Creates a new project in a directory that does not exist yet. The directory
argument is required; `altair new` or `altair new --name x` reports `CLI007`
(exit 2). An existing destination path is rejected with `CLI008`; use `init`
for an existing directory. Output and files match `init`, with the first line
`created project '<name>' in '<absolute path>'`.

### `altair build [--target <name>] [--profile <name>] [--clean] [--dry-run]`

Builds a Nirqoba project.

1. Discovers `build.altair` upward from the current directory and validates it.
2. Plans tasks for the target and profile.
3. With `--dry-run`, renders the plan to stdout and exits without filesystem
   or process side effects.
4. Otherwise runs the incremental executor and prints compiler output, one
   `task <id>: <state>` line per task (with optional ` - <message>` and
   ` (rebuild reason: <reason>)`), the
   `incremental summary: executed <X>, up-to-date <Y>, skipped <Z>, compiler launches <N>`
   line, and `build succeeded` or `build failed`.
5. `--clean` ignores prior incremental state for this build and rebuilds every
   task, still writing fresh state.

A successful build must produce a verified artifact; a stale artifact is
removed before compilation so a failed compile never leaves an older artifact
runnable.

### `altair plan [--target <name>] [--profile <name>]`

Inspects the build plan without executing tasks. Prints the same deterministic
plan text as `build --dry-run`, including the inspection-only header, task
order, kinds, profiles, artifact path, and `execution: executable` or
`execution: planned only` markers. `--dry-run` and `--clean` are rejected with
`CLI004`.

### `altair run [--target <name>] [--profile <name>] [-- <args...>]`

Builds the project incrementally (without printing the incremental summary),
then executes the verified artifact with the project root as working directory.
Everything after the first `--` is forwarded verbatim as program arguments,
including tokens that look like options. The program's stdout and stderr are
appended to Altair's streams. A non-zero program exit code becomes Altair's
exit code; abnormal termination or a non-zero exit also reports `EXEC009`.
`--clean` is rejected with `CLI004`.

### `altair clean`

Removes the configured output directory when it is a safe strict descendant of
the project root, then removes Altair's build state (`.altair/build-state.txt`
and its temp sibling; `.altair` only when it becomes empty). Sources and
unrelated files are preserved. Prints `removed output directory '<dir>'` or
`nothing to clean: output directory '<dir>' does not exist`, and
`removed build state` when state files were removed. Accepts no options.

## Exit codes

| Code | Constant | Meaning |
|---:|---|---|
| 0 | `SUCCESS` | Command completed successfully. |
| 1 | `FAILURE` | Runtime failure (build, plan, graph, execution, load, scaffold). |
| 2 | `USAGE` | Invalid command line (`CLI00*`). |
| 3 | `NOT_IMPLEMENTED` | Reserved; `CLI010` still maps here, but no registered command emits it. |
| 70 | `INTERNAL` | Unexpected internal failure, such as a failed stream write or pure evaluation of an executable command. |

`run` returns the launched program's exit code when it exits non-zero.

## Diagnostics

Failures are reported on stderr as:

```text
error[<code>]: <message>
  hint: <hint>
```

Located manifest diagnostics include the source line and a caret.

| Code | Meaning |
|---|---|
| `CLI001` | Unknown command. |
| `CLI002` | Unknown option. |
| `CLI003` | Missing command. |
| `CLI004` | Unexpected argument or option for this command. |
| `CLI005` | Missing option value. |
| `CLI006` | Project discovery or manifest load failure. |
| `CLI007` | Missing or empty required argument (`new` without a directory, empty `--name` or directory). |
| `CLI008` | Scaffold error (existing destination, overwrite refusal, invalid or underivable name, write failure). |
| `CLI010` | Reserved not-implemented mapping; no command emits it. |
| `LEX*`, `PARSE*` | Manifest lexer/parser diagnostics. |
| `SEM001`-`SEM014` | Manifest semantic diagnostics. |
| `GRAPH001`-`GRAPH007` | Build graph validation and cycle diagnostics. |
| `PLAN001`-`PLAN005` | Planning input, profile, target, output-kind, and host compatibility diagnostics. |
| `EXEC001`-`EXEC010` | Execution, compiler, artifact, program, and state diagnostics. |

See [`architecture/cli.md`](architecture/cli.md) for the internal dispatch and
handler contracts.
