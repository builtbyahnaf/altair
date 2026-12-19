# Altair TODO

This file tracks deferred roadmap work and confirmed missing Nirqoba
capabilities that affect Altair. The missing-capability protocol is defined in
`AGENTS.md`.

## Missing Nirqoba capabilities

### 1. Portable standard-stream output (stdout and stderr)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Capability name:** Explicit, portable writing to standard output and standard error streams in the Nirqoba standard library.
- **Affected Altair subsystem:** CLI output and diagnostics (`src/platform/console.nrqba`, `src/cli/dispatch.nrqba`, `src/core/diagnostic.nrqba`).
- **Purpose:** Altair must write normal command output to stdout and diagnostics to stderr so that shell pipelines and test harnesses can separate the two streams. Nirqoba 1.0-stable exposes only the `print` builtin, which always writes to stdout; no `eprint`, `eprintln`, or stream-writing API is present in `env`, `terminal`, or another shipped standard-library module.
- **Technical requirements:** A standard-library facility that writes all bytes of a Nirqoba `string` to a selected standard stream (stdout or stderr) without invoking a shell or constructing a command string, reports write failure without terminating the process, and works with redirected streams such as pipes and files.
- **Expected API:** The exact module and naming follow Nirqoba standard-library conventions. A minimal complete surface is:

  ```text
  module io;

  // Writes the exact bytes of `text` to stdout.
  // Returns true if every byte was written, false on write failure.
  public bool function write_stdout(string text);

  // Writes the exact bytes of `text` to stderr.
  // Returns true if every byte was written, false on write failure.
  public bool function write_stderr(string text);
  ```

- **Required semantics:** Writes the exact string bytes with no added prefix, suffix, or newline; an empty string succeeds and writes nothing; returns `false` on an invalid or closed stream instead of panicking or calling exit; performs no shell interpretation or variable expansion; serializes concurrent calls per stream or otherwise documents ordering guarantees; flushes or documents buffering behavior so redirected output is not lost before process exit.
- **Integration requirements:** Altair isolates all standard-stream access behind `src/platform/console.nrqba` (`write_stdout` and `write_stderr`). When the capability is available, replace the Win32 FFI implementation inside that module with the standard-library calls while keeping its public signatures unchanged. No other Altair module should need modification.
- **Validation requirements:** Integration tests that redirect stdout and stderr independently and verify exact bytes, including empty strings, multi-line text, and text without trailing newlines; a test proving stderr output never appears on stdout and vice versa; a failure-path test that an invalid or closed stream returns `false`; cross-platform tests on every supported target. Acceptance requires Altair to build and pass its CLI smoke tests on Windows, Linux, and macOS with the Win32 FFI removed.
- **Dependencies:** Nirqoba standard-library and runtime support for standard handles on each supported platform.
- **Current mitigation:** `src/platform/console.nrqba` uses a documented Win32 FFI integration (`GetStdHandle` and `WriteFile`) behind the dedicated platform boundary. This is real operating-system integration for Windows, not a mock or placeholder, and it is permitted as native platform integration. It does not provide portability beyond Windows and cannot be replaced until Nirqoba provides the standard-library facility. The public interface is designed so the integration can be swapped without architectural disruption.

### 2. Process execution and output capture

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Capability name:** Child process creation, argument-vector invocation, standard-stream capture, and waiting in the Nirqoba standard library.
- **Affected Altair subsystem:** Future toolchain and external-tool execution layer; currently Phase 01 executable test infrastructure (`scripts/smoke.ps1`).
- **Purpose:** Altair will need to invoke compilers, linkers, and other external toolchains with explicit argument vectors, capture their output, and propagate their exit codes. In addition, in-language CLI tests should be able to execute the compiled `altair.exe`. The `process` module described in `FOR_AGENTS` documentation is not shipped in Nirqoba 1.0-stable: `import process;` fails with `error[NRQ3028]: module 'process' not found`.
- **Technical requirements:** Spawn a program with an explicit argument vector and no shell interpretation, optionally set a working directory and environment, capture stdout and stderr separately without deadlocking when both streams produce large output, wait for completion, and return the exit code. Failures to start the process must be returned as explicit errors.
- **Expected API:** The exact shape follows Nirqoba conventions. A minimal complete surface is:

  ```text
  module process;

  public struct Command {
      public string program;
      public list.List<string_owned> args;
      public string working_directory; // empty inherits the parent directory
  }

  public struct Output {
      public int exit_code;
      public string_owned stdout;
      public string_owned stderr;
  }

  public enum SpawnError {
      ProgramNotFound,
      PermissionDenied,
      InvalidWorkingDirectory,
      IoError(int)
  }

  public result.Result<Output, SpawnError> function run(Command command);
  ```

- **Required semantics:** Arguments are passed verbatim as separate process arguments, including spaces, quotes, and empty strings, with no shell parsing or expansion; standard input is not inherited or is documented; stdout and stderr are captured concurrently without deadlock and remain separated; a process that starts and exits returns `Ok` with its exit code even when nonzero; failure to start returns an explicit `SpawnError`; all process, pipe, and stream handles are closed before return, and no child process is left running when the call returns; working directory and environment behavior is deterministic and documented.
- **Integration requirements:** Altair will wrap the standard-library facility in `src/platform/process.nrqba` for toolchain adapters and later build-engine work. Executable CLI smoke tests will migrate from the PowerShell script to Nirqoba test programs once the capability is verified. No temporary mock of process execution may be used in production paths.
- **Validation requirements:** Tests that verify exact argument boundaries (spaces, quotes, empty arguments), nonzero exit-code propagation, stdout/stderr separation, large simultaneous output on both streams without deadlock, startup failure reporting for a missing program, working-directory handling, environment inheritance/override behavior, and cleanup of handles and child processes.
- **Dependencies:** Nirqoba runtime and standard-library process, pipe, and environment support on each supported platform.
- **Current mitigation:** `scripts/smoke.ps1` runs the compiled `altair.exe` from PowerShell and checks stdout, stderr, and exit codes. This is test infrastructure only; no product functionality is implemented in PowerShell.

## Deferred roadmap work

These items are planned for later phases and are not blocked by the capabilities above unless noted.

- Project manifest specification and parser for `altair.toml`. The file is intentionally not created or parsed yet.
- Project commands `init`, `new`, `build`, and `clean`. They are registered in the CLI and currently report `not implemented yet` with exit code 3.
- Remaining CLI commands listed in the README (`run`, `check`, `test`, `add`, `update`, `tree`, `package`) are not registered yet.
- Build engine, dependency management, workspace management, caching, packaging, and toolchain integration.
