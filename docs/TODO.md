# Altair TODO & Complete Nirqoba Language Audit

This file tracks deferred roadmap work, confirmed missing Nirqoba capabilities
that affect Altair (following the missing-capability protocol in
[`../AGENTS.md`](../AGENTS.md)), and additional language/stdlib/runtime/ecosystem
capabilities that a world-class language should have beyond Altair's immediate
needs.

---

## Re-Audit Update — Nirqoba 1.1-stable (2026-12-24)

The detailed audit below was performed against Nirqoba `1.0-stable`. Altair is
now built and verified with **Nirqoba `1.1-stable`**, which resolves or
partially resolves several entries. The original audit is preserved below for
history; this section is authoritative where it differs.

### Resolved in 1.1-stable

- **Portable stdout/stderr (`io`)** — `lib/std/io.nrqba` now ships
  `write_stdout(string)` and `write_stderr(string)` with complete-write,
  per-stream serialization semantics. `src/platform/console.nrqba` delegates to
  them; the former Win32 FFI implementation was removed. Remaining `io` gaps:
  raw `stdin` reads, TTY detection, explicit flush, and byte-buffer/stream
  abstractions.
- **Process execution (`process`)** — `lib/std/process.nrqba` now ships
  `Command` (`new`, `arg`, `args`, `working_directory`, `inherit_environment`,
  `set_env`, `remove_env`, `set_stdio`, `redirect_stdout`/`stderr`, `spawn`,
  `run`), `Process` (wait, exit_status, terminate, write_stdin, close_stdin,
  read_stdout/stderr bytes, close), `Output`, `SpawnError`, and
  `current_executable()`. `src/platform/command.nrqba` wraps `Command.run` and
  `src/toolchain/compiler.nrqba` uses that boundary. Remaining process gaps:
  configurable timeouts, explicit process-tree termination, and documented
  cross-platform guarantees.
- **Cryptographic hashing (`hash`)** — `lib/std/hash.nrqba` ships `sha256`,
  `sha256_string`, `sha256_file`, `sha512`, `digest_hex`, `hex_encode`/`decode`.
  `src/project/manifest.nrqba` uses SHA-256 fingerprinting. Remaining gaps:
  BLAKE3, HMAC, CSPRNG, constant-time equality, Ed25519/ECDSA.
- **Filesystem (partial)** — `fs` now provides `current_dir`, `temp_dir`,
  `create_temp_file`/`create_temp_dir`, `metadata`, `same_file`,
  `copy_file`/`move_file`, `walk` (deterministic sorted traversal), and
  `path.absolute`/`relative`. Still missing: unified typed error codes, atomic
  write/replace, file locking, symlink controls, streaming handles, and
  cross-platform parity.
- **Environment (partial)** — `env` now has `exists`, `var` (Result), `set`,
  `remove`, `entries`, `args`, `exit`; `fs.current_dir` and
  `process.current_executable` cover directory/executable queries. Still
  missing: `set_current_dir`, home/cache/config dirs, `os`/`arch`/`family`
  queries, and path-list splitting.
- **Compiler/project model status** — `nirqoba` remains a whole-program
  compiler; incremental compilation, machine-readable diagnostics, dep-info
  emission, and a target query API are still absent. The target triple is
  declared behind `src/platform/host.nrqba`.

Subsequent entries that mention `1.0-stable`, absent `io`/`process`/`hash`, or
Win32 FFI for console output are superseded by this section. Entries not listed
above remain valid unless proven otherwise by a focused probe.

### Phase 5 update — execution engine and Nirqoba compiler backend (2026-12-24)

Phase 5 added the sequential executor, safe output handling, and the Nirqoba
compiler backend. No new blocking Nirqoba capability was required for the
implemented scope, but the following gaps remain confirmed and relevant:

- **Process options and abnormal exits** — `process.Command` supports working
  directory, environment inheritance/overrides, stdio pipes, and
  `ExitStatus.abnormal`; `src/platform/command.nrqba` now exposes these through
  `run_with_options`. Still missing: configurable timeouts, explicit
  process-tree termination, and documented cross-platform guarantees. These
  block future timeout/cancellation features, not Phase 5 execution.
- **Environment** — `set_current_dir` remains absent. Altair does not need it:
  child processes receive `working_directory` through the process builder.
- **Compiler/project model** — `nirqoba` remains whole-program; incremental
  compilation, machine-readable diagnostics, and dep-info emission remain
  absent, so the backend invokes `nirqoba build` once and verifies the artifact;
  the plan's `link` task is verify-only. Phase 6 fingerprinting will therefore
  hash source content itself rather than rely on compiler dep-info.
- **Filesystem and serialization** — atomic write/replace, file locking, and
  symlink controls remain absent. `json` stores numbers as double; any build
  state format must account for this (prefer text fields or verify precision).
- **Generic instantiation limit (`NRQ3041`)** — remains open. Phase 5 added
  more workarounds: the CLI command registry uses fixed `command_count()` /
  `command_at()` lookups instead of `List<CommandInfo>`, AST declaration/value
  kind columns use `List<int32>` instead of enum lists, and semantic duplicate
  tracking uses flat parallel columns. The main CLI graph now compiles at 64
  `list_*` combinations; future work must avoid adding generic list element
  types to the main graph.
- **Large-payload enum defect (`NRQ3037`)** — remains open. Phase 5 extends the
  temporary workaround: `src/cli/commands.nrqba` and related command handling
  distinguish `Result.Ok`/`Result.Err` with `is` pattern tests rather than
  `match`/`switch`.

### Phase 6 update — incremental builds, fingerprinting, and persistent state (2026-12-24)

Phase 6 implemented deterministic content-based task fingerprints, project-local
versioned build state (`.altair/build-state.txt`), and incremental execution
without requiring a new blocking Nirqoba capability. The following confirmed
gaps still constrain it:

- **Compiler dependency information (§5.2)** — `nirqoba` still emits no
  dep-info, import list, or machine-readable dependency data. Altair therefore
  computes the compile fingerprint from all discovered source files (content
  hashes) plus manifest/plan/compiler/upstream context. This is correct but
  coarse: editing any discovered source invalidates the Nirqoba compile task.
  Language-level import tracking is **not** implemented or claimed. The
  existing §5.2 request (`--emit=dep-info`, stable toolchain query API) remains
  BLOCKED: Awaiting Nirqoba implementation.
- **Atomic replacement and file locking (§3 filesystem entry)** — Nirqoba 1.1's
  `fs` provides `rename`, but not a documented atomic write/replace primitive
  or file locking. `build_state.save_state` writes a `.tmp` sibling and calls
  `fs.rename`, cleaning up the temp file on failure; this is best-effort
  atomicity only. Concurrent Altair processes writing the same project state
  are not coordinated; the last writer wins and failed/partial state is
  rejected by validation on the next load. Atomic replacement and locking
  remain BLOCKED: Awaiting Nirqoba implementation.
- **Process timeouts / cancellation** — unchanged from Phase 5; a hung
  compiler still blocks execution. Not required for Phase 6 correctness.
- **`NRQ3037` large-payload enum defect** — Phase 6 continues the `is
  Result.Ok(...)`/`is Result.Err(...)` pattern and avoids `match` on large
  payloads.
- **`NRQ3041` generic instantiation limit** — remains open. Phase 6 keeps
  fingerprint/state/executor storage in flat `string_owned`/`int`/`bool` lists
  and adds no new `List<NewStruct>` instantiations to the main graph. The
  main CLI graph still compiles at 64 `list_*` combinations.

### Phase 7 update — release candidate, configuration, distribution (2026-12-25)

Phase 7 hardened the lifecycle, completed configuration/profile/CLI/distribution
work, and made Altair a verified Windows x64 release candidate (`0.1.39-rc`)
without adding an undocumented workaround. The following confirmed gaps and
design limitations remain and are explicitly documented:

- **Procedural build scripting (`build.altair`) — BLOCKED by the declarative
  `.altair` grammar.** The grammar supports only declarations, blocks, and
  literal values: there is no expression, conditional, loop, procedure, or
  import syntax, and no safe script evaluator or sandbox exists in Nirqoba to
  run one. `build.altair` therefore remains strictly declarative. The supported
  configuration model is declared profiles (`debug`, `release`, custom),
  output settings, `compiler.options`/`module_paths`, and
  `linker.libraries`/`options`; see
  [`docs/language/scripting.md`](language/scripting.md) for the exact blocker
  and the documented configuration model. Implementing scripting would require
  a Nirqoba-verified evaluator plus a sandbox/effect model; no fake
  substitution or external interpreter was added.
- **Library artifact creation (static/shared library output) — BLOCKED by the
  verified Nirqoba 1.1 whole-program workflow.** Nirqoba 1.1 builds and links a
  whole program executable; it provides no verified archive/static-library
  creation, and attempting to link separate compiled objects fails because
  each object carries its own `main`. Altair therefore rejects
  non-executable `output.kind` with `PLAN004` at planning instead of emitting a
  misleading artifact. `PLAN005` likewise rejects output platform/architecture
  lists that do not include the running host (`windows`/`x64`). Required
  Nirqoba work: a stable library/object emission mode (compile-to-object
  without linking, archive creation for static libraries, and DLL/import
  library emission for shared libraries) plus a documented linking contract.
- **Library search directories — no verified Nirqoba flag.** Nirqoba 1.1
  exposes `--link-lib <name-or-path>` and `--link-arg <arg>` only; there is no
  verified `-L`/library-directory flag. Altair forwards library names or
  paths via `linker.libraries` and raw linker arguments via `linker.options`
  (`--link-arg`) without inventing a search-directory setting. If a future
  compiler adds a verified search-directory flag, add a dedicated manifest
  property and fingerprint it.
- **`NRQ3037` large-payload enum defect** — remains open; Phase 7 continues
  the `is Result.Ok(...)`/`is Result.Err(...)` pattern instead of `match` on
  large payloads.
- **`NRQ3041` generic instantiation limit** — remains open; Phase 7 adds no new
  `List<NewStruct>` instantiations to the main graph and keeps flat columns,
  fixed registry lookup, and `int32` kind columns.
- **Compiler dependency information (§5.2)** — still absent; compile
  fingerprints continue to hash all discovered source content. Editing any
  discovered source invalidates the Nirqoba compile task. Language-level import
  tracking is not implemented or claimed.
- **Process timeouts/process-tree termination (§2)** — still absent; a hung
  compiler blocks execution and termination is not tree-aware.
- **Filesystem atomic replacement and file locking (§3.2)** — still absent;
  build state uses best-effort temp-file + rename without cross-process
  locking.
- **`NRQ3041`/`NRQ3037` and the above gaps do not block** the implemented
  Phase 7 scope: profiles, configuration validation, library forwarding,
  lifecycle stale-artifact removal, `plan`/`init`/`new`, CLI completion,
  standalone Windows packaging/installation/PATH workflow, examples,
  acceptance suite, tests, benchmarks, and documentation.

---

## Audit Metadata & Methodology

| Field | Value |
|---|---|
| **Original audit date** | 2026-12-22 |
| **Re-audit date** | 2026-12-24 |
| **Compiler audited** | `Nirqoba version 1.0-stable`, re-audited against `1.1-stable` (`C:\Program Files\Nirqoba\bin\nirqoba.exe`) |
| **Backend / Target** | LLVM/MLIR `23.1.4`, `x86_64-pc-windows-msvc` |
| **Altair scope audited** | [`../AGENTS.md`](../AGENTS.md), [`../CONTEXT.md`](../CONTEXT.md), [`../README.md`](../README.md), [`../FOR_AGENTS/ROADMAP.md`](../FOR_AGENTS/ROADMAP.md) (Phases 01–25), existing `src/` |
| **Nirqoba sources inspected** | Installed `lib/std/`, `lib/win32/`, `lib/vulkan/` source files; `docs/VERSION_LOG.md`, `docs/SYNTAX_GUIDELINES.md`, `docs/AGENTS.md`, `docs/KNOWN_DEFECTS.md`, `docs/LANGUAGE_BASELINE.md`, `docs/readiness.md`, `docs/phase6-upgrade-direction.md` |
| **Empirical verification** | 80+ targeted `nirqoba check` / `build` / `run` probes against `1.0-stable` |

### Documentation Drift & Packaging Discrepancies Found During Audit

Before listing missing capabilities, these factual mismatches between Nirqoba's docs and the actual `1.0-stable` Windows toolchain must be noted:

1. **`docs/LANGUAGE_BASELINE.md` §0 is stale (`0.918-beta`).** It still claims generic functions, `where` bounds, `match`, collections, `type` aliases, and `KD-001`/`KD-002` fixes are absent; in `1.0-stable` those exist (and `docs/KNOWN_DEFECTS.md` confirms both `KD-001` and `KD-002` were resolved and gate-verified in `0.957-beta`).
2. **`lib/sqlite` and `lib/audio` are missing from the installed distribution.** `VERSION_LOG.md` (`0.997-prerelease`) reports adding `lib/sqlite` and `lib/audio`, but neither directory exists under `C:\Program Files\Nirqoba\lib\`. `import sqlite;` fails with `NRQ3028`; `import audio;` resolves to `lib/win32/audio.nrqba`. `lib/std/image/` and `lib/std/font/` ship `.nrqba` wrappers, but `nirqoba_image.lib` and `nirqoba_font.lib` are absent from `C:\Program Files\Nirqoba\lib\`.
3. **`import io;` succeeds silently with no usable API.** `lib/std/io.nrqba` does not exist, yet `import io;` passes `nirqoba check` without `NRQ3028` while any call such as `io.write_stderr(...)` or `io.nonexistent()` fails with `NRQ3011: call to undeclared function`.
4. **`docs/AGENTS.md` Rule 21 is partially stale.** It says there is no int-to-string helper, whereas compiler builtins `string.from_int(...)`, `string.to_float(...)`, and `string_builder.{new,append,build}` exist and pass `nirqoba check` (and are used inside `lib/std/time.nrqba`).
5. **`trait` keyword docs are stale.** Docs state `trait` is rejected with `NRQ3036`, yet `trait Foo { ... } impl Foo for S { ... }` actually compiles and runs with exit code 0 in `1.0-stable`.
6. **`FOR_AGENTS` docs mention `process` and other modules not shipped in `1.0-stable`.** `import process;` fails with `NRQ3028`.
7. **`file.nrqba` and `fs.nrqba` overlap with incompatible error conventions.** `file.nrqba` wraps compiler builtins using Win32 error codes; `fs.nrqba` wraps `extern "C" nrq_fs_*` using `errno`-style codes.

### Snapshot: What Actually Works in Nirqoba `1.0-stable` (Verified)

Do **not** treat the following as missing:

- **Core language:** `struct`, `class` (fields, `public`/`private` visibility, `static` methods, instance methods with implicit `self`), `enum` (C-style and payload ADTs), `interface` + `impl Interface for Type` (including generic interfaces), `trait` (accepted at runtime), `type` transparent aliases, `const` scalars/strings, `let`/`var`/`register`, closures (`fn(...) -> T { ... }`, `|x: int| -> int { ... }`), function types, `match` expressions (with guards on `int`/`char`/`bool`/`string`/flat `enum`), exhaustive `switch`, `if`/`else`, `while`, `for`, `do`/`while`, `goto`/labels, single-statement `defer`, `@Nullable` with flow narrowing, `sizeof(T)`, digit separators (`1_000_000`).
- **Generics (partial):** generic `struct`, `class`, `enum`, `interface`, `function`; single-bound `where T: Iface` and multi-param `where T: A, U: B` (verified: missing impl rejected with `NRQ3015`); `impl<T> Drop for Box<T>`; `drop.in_place<T>(&slot)`; `sizeof(T)` in generic functions; nested generic returns (`Option<List<int>>`, `List<List<int>>`).
- **Operators & traits:** `Add`, `Sub`, `Eq`, `Drop` traits; arithmetic, `**`, bitwise, shifts, `++`/`--`, ternary `?:`, postfix `?` (same error type only), `attempt ... fetch_error` (inline & grouped), `as` explicit casts.
- **Memory & concurrency:** CDMM (`owned`, `borrow`, `borrow mut`, `shared`, `managed`, `manual`, arenas, pools, stack promotion, `--inspect-cdmm`), opt-in generational incremental GC (`KD-001` & `KD-002` resolved), `async`/`await` (including `async` class method parsing/building), `Task<T>`, `launch`/`launch_io`, `task_scope`, `with_timeout`, `Channel<T>`, `Stream<T>`/`await for`, coroutine `Mutex`/`Semaphore`.
- **FFI & modules:** `extern "C"` with calling conventions (`__cdecl`, `__stdcall`, `__fastcall`, `__win64`, `__sysv64`, `__vectorcall`), variadics (`...`), `@repr(C)` structs (including extern struct param/return passing `nirqoba check`), opaque `ptr void` handles, `module`/`import`, path import aliasing (`import "path" as alias;`), `Nirqoba.toml` projects with `nirqoba build/run/check/test/new`, `--debug` LLVM `DIBuilder` metadata.
- **Numerics:** `int4`..`int64`, `uint4`..`uint64`, `isize`, `usize`, `byte`, `t1`, `float4`..`float24`, `float`, `double`, `ufloat4`..`ufloat24`.
- **Shipped stdlib (`lib/std/`):** `env` (`args`, `var`, `exit`), `file` (`File`, `Metadata`, `open`, `remove`, `rename`, `mkdir`, `list_dir*`, `metadata`), `fs` (`read_bytes`, `write_bytes`, `exists`, `file_size`, `read_text`, `write_text`, `is_file`, `is_dir`, `create_dir*`, `remove_file`, `remove_dir`, `rename`, `list_dir`), `path` (`is_absolute`, `join`, `normalize`, `dirname`, `basename`, `stem`, `extension`, `with_extension`), `string` (`split`, `join`, `at`, `to_lower`, `to_upper`, `starts_with`, `ends_with`, `replace`, `code_points*`, `trim_start`, `trim_end`, `index_of`, `substring`, `parse_int`, `parse_float`) + builtins (`string.slice`, `string.find`, `string.contains`, `string.trim`, `string.from_int`, `string.to_float`, `string_builder`), `json` (`JsonDocument`, `parse`, `stringify*`), `time` (`now_unix_*`, `monotonic_*`, `sleep_ms*`, `DateTime`, `from_unix_ms`, `format_iso8601`), `random` (Xoshiro256**, SplitMix64, FNV-1a 64-bit, generic `shuffle<T>`), `math`, `math3d`, `terminal` (Win32-only), `option`, `result`, `collections/{list, hashmap, set, text_map}`, `image` (no `.lib`), `font` (no `.lib`).
- **Confirmed absent modules (`nirqoba check` -> `NRQ3028`):** `process`, `net`, `http`, `https`, `tls`, `crypto`, `hash`, `sha256`, `regex`, `glob`, `toml`, `yaml`, `xml`, `csv`, `sync`, `thread`, `threads`, `atomic`, `atomics`, `sqlite`, `compress`, `zlib`, `tar`, `zip`, `archive`, `encoding`, `base64`, `hex`, `unicode`, `utf8`, `fmt`, `format`, `iter`, `cmp`, `ops`, `clone`, `copy`, `semver`, `log`, `logger`, `tracing`, `cli`, `args`, `test`, `bench`, `sys`, `os`, `signal`, `watch`, `reflect`, `meta`, `ffi`, `dl`, `dynlib`.

---

## Missing Nirqoba capabilities

Priority scale:

- **P0 (Critical Blocker):** Blocks core Altair architecture or fundamental roadmap phases; cannot be cleanly worked around in portable Nirqoba.
- **P1 (Required for Production Altair):** Needed for major subsystems (caching, parallelism, registries, cross-platform builds, multi-language toolchains, security, UX).
- **P2 (Important Quality / Ergonomics):** Significantly reduces boilerplate, defects, and maintenance burden across Altair.

### 1. [P0] Portable standard-stream output (stdout and stderr) & `io` stream abstractions

- **Status:** PARTIALLY RESOLVED in 1.1-stable (`io.write_stdout`/`write_stderr` implemented and used by `src/platform/console.nrqba`); remaining stdin/TTY/flush/stream abstractions BLOCKED: Awaiting Nirqoba implementation
- **Capability name:** Explicit, portable writing to standard output and standard error streams (plus `stdin` reading and core `Read`/`Write`/`Seek`/`BufRead`/`BufWrite` stream abstractions) in the Nirqoba standard library.
- **Affected Altair subsystem:** CLI output and diagnostics (`src/platform/console.nrqba`, `src/cli/dispatch.nrqba`, `src/core/diagnostic.nrqba`); Phases 01, 07, 16, 19, 20.
- **Purpose:** Altair must write normal command output (including machine-readable JSON mode for coding agents) to stdout and diagnostics to stderr so that shell pipelines and test harnesses can separate the two streams. Nirqoba `1.0-stable` exposes only the `print` builtin (always stdout) and `input()` (stdin line); no `eprint`, `eprintln`, `lib/std/io.nrqba`, or stream-writing API is shipped. (Note: `import io;` passes `nirqoba check` silently as an empty namespace, while `io.write_stderr(...)` fails with `NRQ3011`.)
- **Technical requirements:** A standard-library facility that writes all bytes of a Nirqoba `string` or byte buffer to a selected standard stream (stdout or stderr) without invoking a shell or constructing a command string, reports write failure without terminating the process, works with redirected streams such as pipes and files, detects TTY status portably (currently Win32-only in `terminal.nrqba`), supports raw `stdin` reads, and flushes streams explicitly.
- **Expected API:** The exact module and naming follow Nirqoba standard-library conventions. A minimal complete surface is:

  ```text
  module io;

  // Writes the exact bytes of `text` to stdout.
  // Returns true if every byte was written, false on write failure.
  public bool function write_stdout(string text);

  // Writes the exact bytes of `text` to stderr.
  // Returns true if every byte was written, false on write failure.
  public bool function write_stderr(string text);

  // Extended stream surface for files, pipes, sockets, and byte buffers:
  public bool function write_stdout_bytes(borrow ptr list.List<uint8> bytes);
  public bool function write_stderr_bytes(borrow ptr list.List<uint8> bytes);
  public bool function flush_stdout();
  public bool function flush_stderr();
  public bool function is_tty_stdout();
  public bool function is_tty_stderr();
  // Plus Read / Write / Seek / BufRead / BufWrite interfaces.
  ```

- **Required semantics:** Writes the exact string bytes with no added prefix, suffix, or newline; an empty string succeeds and writes nothing; returns `false` (or `Err`) on an invalid or closed stream instead of panicking or calling exit; performs no shell interpretation or variable expansion; serializes concurrent calls per stream or otherwise documents ordering guarantees; flushes or documents buffering behavior so redirected output is not lost before process exit.
- **Integration requirements:** Altair isolates all standard-stream access behind `src/platform/console.nrqba` (`write_stdout` and `write_stderr`). When the capability is available, replace the Win32 FFI implementation inside that module with the standard-library calls while keeping its public signatures unchanged. No other Altair module should need modification.
- **Validation requirements:** Integration tests that redirect stdout and stderr independently and verify exact bytes, including empty strings, multi-line text, binary/UTF-8 bytes, and text without trailing newlines; a test proving stderr output never appears on stdout and vice versa; a failure-path test that an invalid or closed stream returns `false`; cross-platform tests on every supported target. Acceptance requires Altair to build and pass its CLI smoke tests on Windows, Linux, and macOS with the Win32 FFI removed.
- **Dependencies:** Nirqoba standard-library and runtime support for standard handles on each supported platform.
- **Current mitigation:** `src/platform/console.nrqba` uses a documented Win32 FFI integration (`GetStdHandle` and `WriteFile`) behind the dedicated platform boundary. This is real operating-system integration for Windows, not a mock or placeholder, and it is permitted as native platform integration. It does not provide portability beyond Windows and cannot be replaced until Nirqoba provides the standard-library facility. The public interface is designed so the integration can be swapped without architectural disruption.

### 2. [P0] Process execution and output capture

- **Status:** PARTIALLY RESOLVED in 1.1-stable (`process.Command`/`Process`/`Output`/`SpawnError` implemented; wrapped by `src/platform/command.nrqba`); timeouts, process-tree termination, and cross-platform guarantees remain BLOCKED: Awaiting Nirqoba implementation
- **Capability name:** Child process creation, argument-vector invocation, environment/cwd control, standard-stream capture, streaming I/O, timeouts, and waiting/termination in the Nirqoba standard library.
- **Affected Altair subsystem:** Future toolchain and external-tool execution layer, build execution engine, test runner, custom build-script runner, plugin execution; currently Phase 01 executable test infrastructure (`scripts/smoke.ps1`). Phases 07, 08, 10, 15, 17, 21.
- **Purpose:** Altair will need to invoke compilers, linkers, test binaries, and other external toolchains with explicit argument vectors (zero shell injection), capture their output separately, stream output live, enforce timeouts, and propagate their exit codes/signals. In addition, in-language CLI tests should be able to execute the compiled `altair.exe`. The `process` module described in `FOR_AGENTS` documentation is not shipped in Nirqoba `1.0-stable`: `import process;` fails with `error[NRQ3028]: module 'process' not found`.
- **Technical requirements:** Spawn a program with an explicit argument vector and no shell interpretation (proper Windows quoting per `CommandLineToArgvW`), optionally set working directory and environment (inherit, override, or `clear_env` for reproducibility and security), configure stdin (`null`, `inherit`, `pipe`/bytes), capture stdout and stderr separately without deadlocking when both streams produce large output (plus optional streaming callbacks), wait / `try_wait` / `wait_timeout`, graceful termination and hard kill **including child process trees** (Windows Job Objects / POSIX process groups), PATH resolution, and return explicit startup errors.
- **Expected API:** The exact shape follows Nirqoba conventions. A minimal complete surface is:

  ```text
  module process;

  public struct EnvVar {
      public string_owned key;
      public string_owned value;
  }

  public struct Command {
      public string program;
      public list.List<string_owned> args;
      public string working_directory; // empty inherits the parent directory
      public bool clear_env;
      public list.List<EnvVar> env_overrides;
  }

  public struct Output {
      public int exit_code;
      public int signal; // 0 when exited normally
      public bool timed_out;
      public string_owned stdout;
      public string_owned stderr;
  }

  public enum SpawnError {
      ProgramNotFound,
      PermissionDenied,
      InvalidWorkingDirectory,
      InvalidArgument,
      IoError(int)
  }

  public result.Result<Output, SpawnError> function run(Command command);
  // Plus streaming Child handle: spawn, write_stdin, read_stdout/stderr, try_wait, wait, wait_timeout, kill, kill_tree.
  ```

- **Required semantics:** Arguments are passed verbatim as separate process arguments, including spaces, quotes, backslashes, Unicode, and empty strings, with no shell parsing or expansion; standard input behavior is explicit; stdout and stderr are captured concurrently without deadlock and remain separated even for multi-MB outputs; a process that starts and exits returns `Ok` with its exit code even when nonzero; failure to start returns an explicit `SpawnError`; all process, pipe, and stream handles are closed before return, and no child process is left running when the call returns; working directory and environment behavior is deterministic and documented.
- **Integration requirements:** Altair will wrap the standard-library facility in `src/platform/process.nrqba` for toolchain adapters and later build-engine work. Executable CLI smoke tests will migrate from the PowerShell script to Nirqoba test programs once the capability is verified. No temporary mock of process execution may be used in production paths.
- **Validation requirements:** Tests that verify exact argument boundaries (spaces, quotes, empty and Unicode arguments), nonzero exit-code propagation, stdout/stderr separation, large simultaneous output on both streams without deadlock, startup failure reporting for a missing program, working-directory handling, environment inheritance/override/clear behavior, timeout and process-tree kill, and cleanup of handles and child processes.
- **Dependencies:** Nirqoba runtime and standard-library process, pipe, Job Object / process-group, and environment support on each supported platform.
- **Current mitigation:** `scripts/smoke.ps1` runs the compiled `altair.exe` from PowerShell and checks stdout, stderr, and exit codes. This is test infrastructure only; no product functionality is implemented in PowerShell.

### 3. Standard library, OS & platform gaps (Altair Phases 02–25)

#### 3.1 [P0] Cryptographic hashing, CSPRNG & signature verification (`crypto`)

- **Status:** PARTIALLY RESOLVED in 1.1-stable (`hash` provides SHA-256/SHA-512 and hex helpers; used for manifest fingerprinting); BLAKE3, HMAC, CSPRNG, constant-time equality, and signature verification BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Input fingerprinting, content-addressed build cache, lockfile integrity, package verification, supply-chain security; Phases 11, 12, 13, 14, 21.
- **Purpose:** Nirqoba `1.0-stable` ships only non-cryptographic Xoshiro256** and FNV-1a 64-bit (`lib/std/random.nrqba`), and `hashmap.nrqba` uses `% 1000003`. None are safe for content addressing, cache keys, lockfiles, or untrusted inputs.
- **Technical requirements:** Streaming & one-shot **SHA-256**, **SHA-512**, and **BLAKE3**; **HMAC-SHA256**; OS-backed **CSPRNG** (`BCryptGenRandom` / `getrandom`); **constant-time byte equality**; **Ed25519** (and ideally **ECDSA P-256**) signature verification; secure memory zeroing on `Drop`.
- **Expected API (minimal):** `crypto.sha256(bytes)`, `crypto.blake3(bytes)`, streaming `Hasher` (`new`, `update`, `finalize`), `crypto.random_bytes(out) -> Result<void, CryptoError>`, `crypto.ct_eq(a, b) -> bool`, `crypto.ed25519_verify(pubkey, msg, sig) -> bool`.
- **Required semantics:** Matches NIST / BLAKE3 / RFC 8032 vectors; zero-allocation streaming; CSPRNG fails explicitly if OS entropy fails (never falls back to weak PRNG).

#### 3.2 [P0] Complete, unified, atomic & safe filesystem API (`fs` & `file` unification)

- **Status:** PARTIALLY RESOLVED in 1.1-stable (`fs` adds `current_dir`, `temp_dir`, `create_temp_file`/`create_temp_dir`, `metadata`, `same_file`, `copy_file`/`move_file`, `walk`); unified error codes, atomic replacement, locking, symlink controls, and streaming handles remain BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Manifest loading, build graph I/O, incremental fingerprinting, build cache, lockfiles, packaging, security (path traversal / symlink attacks); Phases 04, 06, 11, 12, 14, 18, 21.
- **Purpose:** Nirqoba `1.0-stable` ships two overlapping, incompatible modules (`lib/std/file.nrqba` using Win32 error codes and `lib/std/fs.nrqba` using `errno` codes). `file.File` has no `read`/`write`/`seek`/`flush`/`tell` methods and `file.open` does not return `Result`. `fs.read_bytes` copies bytes one-by-one through `nrq_fs_byte_at(raw, i)`.
- **Missing capabilities:**
  - Unified typed `FsError` enum (`NotFound`, `PermissionDenied`, `AlreadyExists`, `NotADirectory`, `IsADirectory`, `DirectoryNotEmpty`, `InvalidPath`, `CrossDevice`, `IoError(int)`).
  - Buffered & streaming `File` handle (`open_read`, `open_write`, `open_append`, `open_options` -> `Result<File, FsError>`, `read`, `read_exact`, `read_to_end`, `write`, `write_all`, `seek`, `tell`, `flush`, `sync_all`/`fsync`, `truncate`).
  - Bulk `read_bytes` / `write_bytes` without per-byte FFI loop.
  - Rich `Metadata` (`size`, `is_file`, `is_dir`, `is_symlink`, `is_readonly`, `permissions`, `created_ns`, `modified_ns`, `accessed_ns`, `file_id`/`inode`, `hard_link_count`) and `symlink_metadata` (`lstat`, no symlink following).
  - `copy`, `remove_dir_all`, `canonicalize`/`realpath`, `read_link`, `symlink_file`, `symlink_dir`, `hard_link`, `set_permissions`.
  - `walk_dir` (recursive traversal with symlink-loop protection and ignore filters).
  - `temp_dir()`, `create_temp_file()`, `create_temp_dir()` (CSPRNG naming with `O_EXCL`/`CREATE_NEW`, auto-cleanup guard).
  - **Atomic file replacement (`write_atomic(path, bytes)`)**: write temp file in same directory + `fsync` + atomic rename.
  - **Advisory file locking (`lock_shared`, `lock_exclusive`, `try_lock`, `unlock`)**: cross-process coordination for cache directories and `altair.lock`.
  - **Hard-link / reflink / CoW copy** for fast cache materialization.

#### 3.3 [P0] Environment, working directory & host introspection (`env`)

- **Status:** PARTIALLY RESOLVED in 1.1-stable (`env.exists`/`set`/`remove`/`entries`, Results from `env.var`, `fs.current_dir`, `process.current_executable`); `set_current_dir`, home/cache/config dirs, and `os`/`arch`/`family` queries remain BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Project/workspace discovery, toolchain resolution, build-environment isolation, cache location resolution, platform detection; Phases 05, 06, 07, 08, 19.
- **Purpose:** `lib/std/env.nrqba` currently exposes only `args()`, `var(name)`, and `exit(code)`.
- **Missing APIs:** `current_dir()`, `set_current_dir(path)`, `current_exe()`, `set_var(name, value)`, `remove_var(name)`, `vars()`, `var_os` (non-UTF-8 OS values), `home_dir()`, `cache_dir()`, `config_dir()`, `temp_dir()`, `pid()`, `os()`/`arch()`/`family()`/`pointer_width()`, `split_paths`/`join_paths` (`;` vs `:`), `exe_suffix()`/`dll_prefix()`/`dll_suffix()`/`lib_prefix()`/`lib_suffix()`.

#### 3.4 [P0] OS threads, atomics, synchronization & parallel execution (`thread`, `sync`, `atomic`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Parallel build scheduler, parallel artifact hashing, parallel cache I/O, concurrent test execution, live output multiplexing; Phases 10, 11, 15, 22.
- **Purpose:** Nirqoba `1.0-stable` has only stackless coroutines (`async`/`await`), `Task<T>`, coroutine-local `Mutex`/`Semaphore`, and `Channel<T>`/`Stream<T>` limited to one-word messages. There is no `thread`, `sync`, or `atomic` module (`NRQ3028`), no `RwLock`, `Condvar`, `Barrier`, `Once`, or `Atomic*`, and no `Send`/`Sync` markers. Additionally, `await task.select(...)` and `await task.join(...)` failed `nirqoba check` with `NRQ2002` in probes.
- **Technical requirements:** `thread.spawn`/`JoinHandle<T>`/`join`/`yield_now`/`available_parallelism`/`current_id`/`sleep`/scoped threads; `atomic` (`AtomicBool`, `AtomicInt32`, `AtomicInt64`, `AtomicUsize`, `AtomicPtr<T>` with explicit memory orderings); `sync` (OS-blocking `Mutex<T>` + `MutexGuard<T>`, `RwLock<T>`, `Condvar`, `Barrier`, `Once`, `OnceCell<T>`, `Arc<T>`, multi-word/owned-type MPSC/MPMC channels); compiler-verified `Send`/`Sync` markers; working `task.join` and `task.select`.

#### 3.5 [P0] Cross-platform runtime & stdlib parity (Linux, macOS, ARM64)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Entire platform layer & cross-platform qualification; Phases 01, 19, 24.
- **Purpose:** `nirqoba` `1.0-stable` targets only `x86_64-pc-windows-msvc`. `lib/std/terminal.nrqba` is 100% Win32 FFI (`GetStdHandle`, `GetConsoleMode`, `ReadConsoleInputA`, `FlushFileBuffers`), and `runtime/` allocators and I/O are Windows-specific (`phase6-upgrade-direction.md`).
- **Technical requirements:** POSIX implementations for allocators, GC safepoints/signals, `io`, `fs`, `file`, `env`, `time`, `process`, `terminal` (termios/ANSI/SIGWINCH), `net`, `thread`/`sync`, and cross-target codegen/linking.

#### 3.6 [P1] Networking, DNS, TLS & HTTP/HTTPS client (`net`, `tls`, `http`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Remote package registries, dependency downloads, remote build cache client, update checks; Phases 12, 13, 18, 21.
- **Purpose:** No `net`, `tls`, or `http` module exists (`NRQ3028`). Legacy `socket.*` builtins are minimal client-only primitives (no listen/accept/DNS/TLS).
- **Technical requirements:** TCP (`TcpStream`, `TcpListener`), UDP (`UdpSocket`), DNS (`resolve_host`), IPv4/IPv6, TLS 1.3 with system root-CA store & strict hostname/SNI verification, HTTP/1.1+2 client (redirects with limit, headers, streaming, proxies, timeouts, retries, decompression, size limits).

#### 3.7 [P1] Compression & secure archive extraction/creation (`compress`, `archive`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Local/remote build cache compression, package unpacking & creation, distribution bundles; Phases 12, 13, 18, 21.
- **Purpose:** No `compress`, `zlib`, `tar`, or `zip` module exists (`NRQ3028`).
- **Technical requirements:** Streaming gzip/deflate and zstd; `tar`/`zip` reader/writer with built-in defenses against `..` path traversal, absolute paths, symlink/hardlink escapes outside target root, device files, duplicate-entry collisions, and decompression-bomb limits.

#### 3.8 [P1] Standard collections maturity & missing deterministic data structures (`collections`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation (stdlib expansion + compiler/trait prerequisites)
- **Affected Altair subsystem:** Manifest AST, dependency graph, build DAG, topological sort, scheduler priority queue, symbol interning, cache index, lockfiles; Phases 02–25.
- **Confirmed defects & gaps in shipped `lib/std/collections/`:**
  1. **`HashMap<K, V>` and `Set<T>` never grow or rehash.** Both return `false` once `count * 2 >= capacity` (`hashmap.nrqba:80`, `set.nrqba:87`).
  2. **Weak, HashDoS-vulnerable string hash.** `hashmap.hash_text` uses `(total * 31 + byte) % 1000003`.
  3. **Manual hash argument passing** (no `Hash` interface).
  4. **`List<T>` missing operations:** `pop`, `remove`, `swap_remove`, `insert`, `reserve`, `shrink_to_fit`, `extend`, `retain`, `reverse`, `sort`/`sort_by`, `binary_search`, `clone`, `as_view`, and non-copying borrow accessors (`get_ref`/`get_mut`; `list_get<T>` currently returns `T` by value).
  5. **No `BTreeMap<K, V>` / `BTreeSet<T>`** (deterministic sorted iteration for reproducible lockfiles, manifests, build graphs, and cache keys).
  6. **No `VecDeque<T>`** (O(1) queue for BFS / Kahn's topological sort).
  7. **No `BinaryHeap<T>`** (priority queue for critical-path scheduling).
  8. **No `BitSet`** (visited/dirty/reachability sets).
  9. **No `StringInterner`** (deduplicated paths, target names, package IDs).
  10. **No `LruCache<K, V>`** (bounded metadata/stat/hash caches).

#### 3.9 [P1] TOML, encoding formats & lossless JSON (`toml`, `encoding`, `json`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** `build.altair` parsing/validation, `altair.lock` serialization, agent JSON harness, registry protocols, Win32 UTF-16 path bridging; Phases 03, 04, 14, 18, 20, 21.
- **Confirmed gaps:** No `toml` module (`NRQ3028`) — needs TOML 1.0 parser/serializer preserving source spans and formatting/comments; no `encoding` module (`hex`, `base64`, `percent_encode`/`url`, `utf8` <-> `utf16`/WTF-8); **`json.nrqba` stores all numbers as `double`** (`num_vals: List<double>`), losing precision for `int64`/`uint64` above `2^53`, and needs streaming I/O + duplicate-key rejection mode.

#### 3.10 [P1] Glob matching & ReDoS-safe regular expressions (`glob`, `regex`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Source/test discovery, `.gitignore`/`.altairignore` rules, cache input filters, toolchain diagnostic parsers; Phases 05, 08, 11, 15, 16.
- **Purpose:** No `glob` or `regex` module exists (`NRQ3028`). Needs glob (`*`, `**`, `?`, `[a-z]`, `{a,b}`, escaping) and linear-time NFA/DFA regex (immune to catastrophic backtracking / ReDoS) with captures and compile-time size limits.

#### 3.11 [P1] Complete path & URI handling (`path`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Workspace root discovery, path-traversal prevention, cross-platform toolchain command generation, incremental fingerprinting; Phases 05, 06, 11, 19, 21.
- **Gaps in shipped `lib/std/path.nrqba`:** Missing `relative_to`/`diff`, `absolute`/`canonicalize`, `components()`/`ancestors()`, Windows verbatim/UNC (`\\?\C:\...`, `\\server\share\...`), OS-native separator formatting (`to_native_sep`), case-sensitivity-aware comparison, and `file://`/package URL parsing.

#### 3.12 [P1] OS signals, file watching, dynamic library loading & host limits (`signal`, `watch`, `dynlib`, `sys`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Graceful build cancellation (Ctrl+C), watch/daemon mode, native plugin loading, resource budgeting; Phases 10, 17, 19, 22.
- **Missing modules (`NRQ3028`):** `signal` (`SIGINT`/`SIGTERM`/`SIGHUP`/`SetConsoleCtrlHandler`), `watch` (`ReadDirectoryChangesW`/`inotify`/`FSEvents`/`kqueue` with debouncing & overflow flags), `dynlib` (`LoadLibraryW`/`dlopen`), `sys` (CPU topology/cores, physical/available RAM, page size, hostname, OS version, process memory/CPU usage).

#### 3.13 [P1] String formatting, `string_builder` API & Unicode (`string`, `fmt`, `unicode`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Diagnostics, progress UI, CLI help/tables, lockfiles, command formatting; Phases 01, 04, 16, 20, 23.
- **Confirmed gaps:** No `fmt` module (`Display`, `Debug`, `Formatter`); undocumented `string_builder` lacks documented `reserve`/`clear`/`len`/`is_empty`/`append_char`/`append_int`/`append_float`/`append_bytes`/`append_slice`; `string.nrqba` is ASCII-only and lacks `pad_left`/`pad_right`/`repeat`/`lines`/`split_once`/`rsplit_once`/`strip_prefix`/`strip_suffix`/`parse_bool`/`parse_uint`/`is_valid_utf8`/`from_utf8`/`from_utf8_lossy`/`to_bytes`/`contains_char`; no `unicode` module (categories, full case folding, NFC/NFD normalization for macOS filenames, grapheme/display width for TUI alignment).

#### 3.14 [P1] Time, `Duration`, `Instant` & nanosecond precision (`time`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Incremental mtime comparisons, build phase profiling, cache TTL, timeouts, log timestamps; Phases 11, 12, 16, 22.
- **Gaps in shipped `lib/std/time.nrqba`:** No `Duration`/`Instant` types, no nanosecond API (`now_unix_ns`, `monotonic_ns`), no `parse_iso8601`, no local timezone conversion or custom formatting, no monotonic deadline/timer helper.

#### 3.15 [P2] `Result<T, E>` and `Option<T>` combinators

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** All subsystems.
- **Gaps in shipped `option.nrqba` / `result.nrqba`:** Only `option_unwrap_or` and `result_unwrap_or` exist. Missing `map`, `map_err`, `and_then`, `or_else`, `unwrap_or_else`, `unwrap_err`, `expect`, `ok_or`, `ok_or_else`, `is_some`, `is_none`, `is_ok`, `is_err`, `as_ref`, `transpose`, `flatten`, `inspect`, `inspect_err`.

#### 3.16 [P2] CLI parsing, structured logging/tracing & SemVer (`args`, `log`, `semver`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Phases 01, 13, 14, 16, 20, 22, 23.
- **Purpose:** Reusable `args` (subcommands, flags, env fallback, shell completions), `log`/`tracing` (levels, structured KV fields, spans, JSON sink), `semver` (SemVer 2.0 parse, precedence, ranges `^`/`~`/`>=`/`<`/`*`, solver helpers).

#### 3.17 [P2] In-language testing & benchmarking harness (`test`, `bench`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Affected Altair subsystem:** Phases 24, 25.
- **Purpose:** Assertion library with diffs (`assert_eq`, `assert_ne`, `assert_ok`, `assert_err`, `assert_contains`), named test registration & filtering, `--json` output, parallel execution, isolated temp-dir fixtures, `should_panic`, statistical microbenchmarking (`warmup`, median/p95/p99, black-box barrier).

#### 3.18 [P2] Packaging consistency for bundled optional libraries (`sqlite`, `audio`, `image`, `font`)

- **Status:** BLOCKED: Awaiting Nirqoba distribution fix
- **Affected Altair subsystem:** Optional local build-cache metadata index (SQLite); Phases 12, 22.
- **Purpose:** Align the installed Windows toolchain with `VERSION_LOG.md` (`0.997-prerelease`) by shipping `lib/sqlite`, `lib/audio`, `nirqoba_image.lib`, and `nirqoba_font.lib` (or updating docs accurately).

---

### 4. Core language & type-system gaps (empirically verified on `1.0-stable`)

#### 4.1 [P0] Generic type argument inference

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `id(42)` -> `error[NRQ3015]: 'id' is a generic function; name the types this call is written for: 'id<T>(...)'`.
- **Impact:** Calling `list.list_push<T>(&xs, v)` / `hashmap.map_get<K, V>(&m, k, h)` with explicit types everywhere severely hurts maintainability across Altair.

#### 4.2 [P0] Complete generic constraints, multi-bounds, parameterized bounds, associated types & default type params

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:**
  - `where T: A + B` -> `error[NRQ2002]: expected '{' to start the function body, found '+'`
  - `where T: Eq2<T>` -> `error[NRQ2002]: expected '{' to start the function body, found '<'`
  - `interface Iter { type Item; ... }` -> `error[NRQ2003]: expected a type, found 'type'`
  - `struct Box<T = int>` -> `error[NRQ2002]: expected '>' to close generic type parameter list, found '='`
  - `interface Sub: Super` -> `error[NRQ2002]: expected '{' to open the interface body, found ':'`
  - `int function id<int>(int x)` -> `error[NRQ2002]: expected a type parameter name, found 'int'` (no explicit specialization)

#### 4.3 [P0] Generic methods on interfaces do not instantiate

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `interface M { void function go<T>(T x); }` parses (`exit=0`), but calling `m.go<int>(2)` fails with `error[NRQ3015]: argument 1 of 'go' must be of type 'T', not 'int'`.

#### 4.4 [P0] Inherent `impl` blocks (`impl<T> Struct<T>`) & `static` methods on `struct`

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:**
  - `impl<T> Box<T> { ... }` -> `error[NRQ2002]: expected 'for' after 'impl Box'`
  - `struct S { public static function make(int v) -> S { ... } }` -> `error[NRQ2003]: expected a type, found 'static'`

#### 4.5 [P0] Owned/boxed interface return values & dynamic-dispatch lifetime safety

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `Show function make() { return S { x: 42 }; }` -> `error[NRQ3015]: cannot return 'S' as 'Show': the interface would refer to an object that dies with this function`.
- **Impact:** Blocks factory functions returning polymorphic adapters (`Result<Box<ToolchainAdapter>, Error>`). Note: storing concrete values inside `List<Draw>` built and ran (`exit=0`), but both ownership semantics and field-destructor invocation on interface drop must be guaranteed.

#### 4.6 [P0] Recursive ADTs and heap-allocated recursive structs

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `enum Expr { Lit(int), Add(owned ptr Expr, owned ptr Expr) }` passes `nirqoba check`, but `memory.allocate<Expr>(sizeof(Expr))` fails with `error[NRQ3011]: undefined allocated type 'Expr'`.
- **Impact:** Blocks ASTs/trees for manifests, TOML, expressions, dependency graphs, and diagnostics without manual parallel index-pool arrays (as `lib/std/json.nrqba` currently has to do).

#### 4.7 [P0] Conditional compilation attributes (`@cfg`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `@cfg(windows) int function f() { return 1; }` -> `error[NRQ2002]: expected 'repr(C)' after '@'`.
- **Needed:** `@cfg(target_os = ...)`, `@cfg(target_arch = ...)`, `@cfg(pointer_width = ...)`, `@cfg(debug)`/`@cfg(release)`, `@cfg(feature = ...)`, `all(...)`/`any(...)`/`not(...)` on declarations, fields, imports, and statements.

#### 4.8 [P0] Module re-exports (`public import`) & hierarchical visibility

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `public import option;` -> `error[NRQ2001]: expected a declaration, found 'import'`. Also needs `public(package)` / `public(module)` visibility.

#### 4.9 [P0] Error-type conversion on postfix `?` (`From` / `Into` integration)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** Propagating `Result<int, E1>` inside a function returning `Result<int, E2>` fails with `error[NRQ3015]: '?' propagates 'E1' but the enclosing function returns errors of type 'E2'`.

#### 4.10 [P1] Generic type aliases

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `type Pair<A, B> = (A, B);` -> `error[NRQ2002]: expected '=' after 'type Pair'`.

#### 4.11 [P1] Distinct newtypes (`newtype` / opaque `type`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified behavior:** `type Meters = int; type Seconds = int; let Meters m = 5; let Seconds s = m;` passes `nirqoba check` (`exit=0`) — `type` is purely transparent, unable to prevent `NodeId`/`PackageId`/`TargetId`/`Digest` mix-ups.

#### 4.12 [P1] Const generics / compile-time value parameters

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `struct Arr<T, const int N>` -> `error[NRQ2002]: expected a type parameter name, found 'const'`.

#### 4.13 [P1] `Iterator` interface & `for ... in` for user/stdlib collections and ranges

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `for (x in xs)` on `List<int>` -> `error[NRQ3015]: 'for ... in' requires an array, dynamic_array, or array_view, not 'List<int>'`; `0..10` -> `error[NRQ2002]`.

#### 4.14 [P1] Expanded standard operator & marker interfaces

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `Mul`, `Div`, `Ord`, `Index`, `Neg`, `BitAnd`, `Clone`, `Hash`, `Display`, `From` all fail with `error[NRQ3011]: unknown interface '...'`. Only `Add`, `Sub`, `Eq`, and `Drop` exist today.
- **Needed:** `Mul`, `Div`, `Rem`, `Neg`, `Not`, `PartialEq`/`Eq`, `PartialOrd`/`Ord`, `Index`/`IndexMut`, `BitAnd`/`BitOr`/`BitXor`/`Shl`/`Shr`, `Hash`, `Clone`, `Copy`, `Default`, `Display`, `Debug`, `From`/`Into`, `TryFrom`/`TryInto`, `Send`/`Sync`, `Error`.

#### 4.15 [P1] Richer pattern matching (`match`, `if let`, `let ... else`, `while let`, `is`)

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** Nested enum patterns `Some(Some(x))` -> `NRQ2002`; tuple matching `match (a, (b, c))` -> `NRQ3015`; or-patterns `1 | 2` and range patterns `3..5` -> `NRQ2002`; `if let` -> `NRQ2002`; `let Some(v) = o else { ... };` -> `NRQ2003`; `is` binding outside `if` -> `NRQ2002`.

#### 4.16 [P1] Compile-time evaluation (`const fn` / `constexpr` / `comptime`) & aggregate constants

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `const int function sq(int x)` -> `NRQ2002`; `comptime int X = 1;` -> `NRQ2001`; `const int V = sq(5);` -> `NRQ3015`; `const int[3]` and `const P` -> `NRQ3015: module-level 'const' requires a scalar or 'string' type`.

#### 4.17 [P1] Labelled `break`/`continue`, `loop { }`, and `defer { ... }` blocks

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `break outer;` -> `NRQ2002`; `loop { break; }` -> `error[NRQ2100]: 'break' is specified for a later phase and is not available in Phase 4` (stale message); `defer { print("a"); }` -> `NRQ2001`.

#### 4.18 [P1] Raw strings, multiline strings, byte literals & string interpolation

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified behavior/diagnostics:** `r"a\nb"` -> `NRQ2002`; multiline string -> `NRQ1007: unterminated string literal`; `"val={x}"` prints literally `val={x}`; no `b"..."` byte-slice literals.

#### 4.19 [P1] Interface default methods, `static` interface methods & `protected` visibility

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** Default method body -> `NRQ2002`; `static` interface method -> `NRQ2003`; `protected` class field -> `NRQ2003` (dead reserved keyword).

#### 4.20 [P1] Closure ergonomics & owning `Fn`/`FnMut`/`FnOnce` abstractions

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `let f = |x| x + 1;` -> `NRQ2002` (no parameter type inference). Also needs `Fn`/`FnMut`/`FnOnce` traits and explicit `move` capture semantics for owning values without forcing GC allocation.

#### 4.21 [P2] Struct field defaults & struct update syntax

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `struct Cfg { public int x = 1; }` -> `NRQ2002`; `P { x: 3, ..a }` -> `NRQ2002`.

#### 4.22 [P2] Default function arguments & named arguments

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostics:** `int function f(int a, int b = 1)` -> `NRQ2002`; `f(b: 1, a: 3)` -> `NRQ2002`. Function overloading is rejected (`NRQ3016`; optional if generics + default/named args exist).

#### 4.23 [P2] `@must_use` & error context / backtrace capture

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Purpose:** Warn on silently ignored `Result<T, E>` (or failure booleans); support chained error causes and optional stack-trace capture.

#### 4.24 [P2] Module-level immutable lazy globals (`OnceCell`/`static`) & thread-local storage

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Verified diagnostic:** `var int g = 0;` at module scope -> `error[NRQ2001]: expected a declaration, found 'var'`.

---

### 5. Compiler, tooling, runtime & ecosystem gaps affecting Altair

#### 5.1 [P0] Incremental compilation & artifact caching inside `nirqoba`

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Purpose:** `nirqoba` compiles the whole merged program per invocation. Altair needs per-module/per-unit incremental compilation and object caching.

#### 5.2 [P0] Machine-readable diagnostics, dep-info emission & toolchain query API

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Purpose:** `--message-format=json`, `--emit=dep-info` (exact files read for invalidation), stable JSON target/capability query (`--print-target-info` / `--print-cfg`), and eventually an embeddable compiler query library / daemon mode.

#### 5.3 [P1] Native PDB/CodeView & DWARF debug info + symbolicated backtraces

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Purpose:** `--debug` emits LLVM `DIBuilder` metadata (`DICompileUnit`, `DISubprogram`, `!dbg`), while native PDB/CodeView and DWARF + panic backtraces remain post-v1.0.

#### 5.4 [P1] Core ecosystem tooling

- **Status:** BLOCKED: Awaiting Nirqoba implementation
- **Missing tools:** `nirqoba fmt`, `nirqoba-lsp`, `nirqoba lint`, `nirqoba doc` (+ doctests), REPL/script mode, coverage (`--coverage` / `llvm-cov`), sanitizers (`ASan`, `UBSan`, `TSan`, `LSan`, leak detector).

#### 5.5 [P1] Known runtime, allocator, GC & memory-model limitations

From `docs/phase6-upgrade-direction.md`, `docs/KNOWN_DEFECTS.md`, and `docs/LANGUAGE_BASELINE.md`:

- Non-Windows allocator/runtime backends absent.
- Global `allocator_mutex` registry contention on explicit allocators.
- GC mutex contention on TLAB refills, oversized/unregistered allocations, metadata, and sweep slices; no parallel mark/sweep, compaction, or size-class/free-slot reuse yet.
- `shared ptr` cycles are refcounted, not cycle-collected.
- Pool tier selection requires a literal size operand (`8192` vs `8 * 1024`).
- Partial interprocedural escape/lifetime analysis; no returned-reference lifetime syntax.
- Stale diagnostics & dead keywords: `loop { break; }` Phase 4 `NRQ2100`; dead `protected` keyword; silent empty `import io;`; stale `NRQ2100`/`NRQ3040` names; need empirical cross-ABI verification for `extern "C"` struct-by-value/return across Win64/SysV64/AAPCS64.

#### 5.6 [P1] Recursive immutable-borrow parameter forwarding corrupts borrow summaries

- **Status:** BLOCKED: Awaiting Nirqoba fix (temporary workaround in place in `src/language/parser.nrqba`)
- **Capability name:** Correct borrow-summary handling for recursive functions that forward an immutable borrow parameter to other functions and recursive calls.
- **Purpose:** Altair's `.altair` parser is a recursive-descent parser. Its token list is read-only and is forwarded through recursive parse functions and helper functions. With parameters declared `borrow ptr List<Token>`, `nirqoba check` reports `NRQ3014` at call sites inside the recursive function, rejecting valid read-only recursive parsing. A minimal recursive forwarding program reproduced the defect outside Altair.
- **Technical requirements:** Borrow checking must accept a function that (a) takes an immutable borrow parameter, (b) forwards it to non-recursive helpers, and (c) forwards it to itself or a mutually recursive function, without requiring the parameter to become mutable. Borrow summaries for recursive calls must not be corrupted by the order of call-site checking or recursion.
- **Expected API:** No new syntax or API is required. Existing `borrow ptr` parameters and normal call syntax should behave consistently for recursive and non-recursive functions. Mutating through an immutable borrow must still be rejected.
- **Required semantics:** Immutable borrow forwarding is always valid regardless of recursion; borrow summaries must be deterministic and independent of declaration order; immutable borrows must not silently acquire mutability; recursive and mutually recursive calls must preserve lifetime and alias checks.
- **Integration requirements:** Once fixed and verified, change token-list parameters in `src/language/parser.nrqba` back from `borrow mut ptr` to `borrow ptr`, remove the workaround comment, keep parser behavior and tests unchanged, and confirm `scripts/check.ps1` remains warning-clean.
- **Validation requirements:** Add a Nirqoba regression test covering direct recursion, mutual recursion, and immutable borrow forwarding to helpers; verify mutation through an immutable borrow still fails; verify Altair's parser with immutable token parameters passes check, parser tests, and the full suite.
- **Affected Altair subsystem:** `.altair` parser (`src/language/parser.nrqba`), with internal signatures used by recursive parse functions. Token type, AST, lexer, and frontend API are unaffected.
- **Dependencies:** Nirqoba compiler borrow checker and borrow-summary computation; no language or standard-library additions are needed.

#### 5.7 [P1] Generic template instantiation convergence limit (`NRQ3041`) in multi-module programs

- **Status:** BLOCKED: Awaiting Nirqoba fix (workarounds in place in `src/project/path_reader.nrqba`, `src/project/semantic.nrqba`, Phase 4/5 `src/build/` flat-column storage, `src/core/command.nrqba` fixed registry lookup, and `src/language/ast.nrqba` `int32` kind columns)
- **Capability name:** Convergent generic template instantiation for standard-library collections of structs with owned fields when many modules are compiled together.
- **Purpose:** Altair's semantic analyzer stores validated paths in `List<ResolvedPath>` (`ResolvedPath` owns `raw` and `value` strings). Adding generic list operations for `ResolvedPath` (for example `list_push<ResolvedPath>`, `list_len<ResolvedPath>`, or `list_get<ResolvedPath>`) inside an imported project module causes compilation of the full `frontend` + `semantic` import graph to fail with `error[NRQ3041]: template 'list.List' needs more than 128 instantiations; the instantiation does not converge` at `lib/std/collections/list.nrqba:12`, followed by cascading `NRQ3033` ownership errors in `analyze`. A standalone program using `list_push<Item>` and `list_len<Item>` on an identical owned-field struct compiles and runs, so the failure is graph-dependent rather than a simple per-type restriction. Adding `list_len<int>` in the same module did not trigger it; `list_new<ResolvedPath>` alone is accepted. The same limit also triggers when the semantic analyzer graph and the standard `hash` module (pulled in by `manifest.load` for SHA-256 fingerprinting) are reachable in one program, even without additional generic list operations; a probe importing only `manifest` and `semantic` fails with the same `NRQ3041` error, while `manifest_text` + `semantic` compiles.
- **Technical requirements:** Template instantiation must converge deterministically for any reachable program graph, including transitive module imports and structs containing owned fields (`string_owned`). Re-instantiating `List<T>` for an additional element type must not restart or cycle existing instantiations, and the compiler must not apply an arbitrary total-instantiation cap that fails valid programs.
- **Expected API:** No new syntax or library API. Existing generic `struct`/`impl` and `lib/std/collections/list.nrqba` functions (`list_new`, `list_push`, `list_len`, `list_get`, `list_set`, `list_push`) should work for user struct types regardless of import graph.
- **Required semantics:** Instantiation is cached per `(template, type arguments)` across the whole compilation unit; instantiation order and module import order must not affect acceptance; the compiler must terminate on cyclic generic references with a precise diagnostic instead of an instantiation-count overflow; ownership and `Drop` generation for elements with owned fields must remain correct.
- **Integration requirements:** Once fixed and verified, remove the direct-slot write workaround in `src/project/path_reader.nrqba` (`(*out_paths).items[(*out_paths).len] = path_value`) and restore normal `list_push<ResolvedPath>` usage, preallocate lists with `list_new<ResolvedPath>(0)` again in `src/project/semantic.nrqba`, and add an integration test that exercises `frontend` + `semantic` with path-set blocks through the public list API. Also let `src/project/loader.nrqba` import `manifest.load` again and restore the manifest SHA-256 field on `LoadedProject`; remove the `manifest_text` split if `manifest.load` can then be called directly alongside semantic analysis. Revisit Phase 4 flat-column storage in `src/build/task.nrqba`, `src/build/graph.nrqba`, and `src/build/plan.nrqba` and replace it with value-struct columns only if doing so preserves public accessors, deterministic ordering, and existing tests; keep flat storage otherwise where it remains a simpler representation.
- **Validation requirements:** A regression test importing the full analyzer graph and using `list_push`/`list_len`/`list_get` on a `List<ResolvedPath>`; a standalone reproduction covering the import-graph dependency; a compilation test importing `manifest` and `semantic` (and using `loader.load_project` with fingerprinting) together; verification that `nirqoba check --warnings=all` and all Altair tests pass with the workaround removed.
- **Affected Altair subsystem:** Project semantic analysis (`src/project/semantic.nrqba`, `src/project/path_reader.nrqba`), manifest loading (`src/project/manifest.nrqba`, `src/project/manifest_text.nrqba`, `src/project/loader.nrqba`, `src/project/inspect.nrqba`), build planning/execution (`src/build/task.nrqba`, `src/build/graph.nrqba`, `src/build/build_model.nrqba`, `src/build/plan.nrqba`, `src/build/planner.nrqba`, `src/build/executor.nrqba`), the CLI command registry (`src/core/command.nrqba`), and the AST (`src/language/ast.nrqba`); latent risk for any future module holding `List<StructWithOwnedFields>`, adding generic list element types to the main CLI graph, or combining `hash` with the analyzer graph.
- **Current mitigation:** `path_reader.read_path_array` writes into a preallocated `List<ResolvedPath>` slot directly and `semantic.analyze_project` allocates path lists with capacity `doc.value_count()`, avoiding generic list operations on `ResolvedPath`; semantic duplicate tracking uses flat parallel columns rather than a list of new structs. To keep the loader compilable with the analyzer graph, `manifest.nrqba` composes `manifest_text.load_text` with hashing instead of duplicating file reading, `loader.nrqba` composes `manifest_text.load_text` with `semantic.analyze_source`, and `LoadedProject` does not carry a fingerprint; callers that only need fingerprinting keep using `manifest.load` (as `inspect` does), but cannot also import the semantic analyzer until Nirqoba is fixed. For Phase 4/5, adding new `List<NewStruct>` types alongside the semantic analyzer triggered the same `NRQ3041` failure, so `TaskTable`, `BuildGraph` adjacency, `BuildPlan` task storage, and executor task state use flat parallel columns built only from already-instantiated element types (`string_owned`, `int`, `bool`, `Diagnostic`). Value structs (`TaskSpec`, `PlanTask`, `TaskKind`, execution rows) are reconstructed from these columns through public accessors, and tests inspect them via those APIs. In the CLI graph, `src/core/command.nrqba` replaced `List<CommandInfo>` with fixed `command_count()`/`command_at(index)` lookup, and `src/language/ast.nrqba` stores declaration/value kind columns as `List<int32>` (casting enums with `as int32`) instead of enum lists; the main executable graph compiles cleanly at 64 `list_*` combinations. The workarounds preserve list representation, public accessors, manifest text behavior, and ownership semantics and are removable once the compiler defect is fixed. They do not change manifest public behavior (`manifest.load` retains its SHA-256 field), but loader fingerprinting is explicitly deferred.
- **Dependencies:** Nirqoba compiler generic template instantiation and ownership/drop generation.

#### 5.8 [P1] False non-exhaustive match (`NRQ3037`) and large-payload enum runtime crash

- **Status:** BLOCKED: Awaiting Nirqoba fix (test workaround using `is` pattern tests in `tests/loader_test.nrqba`)
- **Capability name:** Correct exhaustiveness checking, matching, and value return for enum payloads that own large nested aggregates.
- **Purpose:** `loader.load_project` returns `Result<LoadedProject, ProjectLoadError>`, and `LoadedProject` contains `SemanticResult`, which contains the full `ProjectModel` (including retained `SourceLocation` metadata). `tests/loader_test.nrqba` matches that `Result` to distinguish a loaded project from a manifest failure. `nirqoba check` rejects the match with `error[NRQ3037]: 'match' on enum 'result.Result<loader.LoadedProject, loader.ProjectLoadError>' does not cover Ok; name every variant or add a '_' arm` even though both `Result.Ok` and `Result.Err` arms are present; adding a `_` arm does not suppress the error. `switch` on the same value fails identically, and matching `Result<ProjectModel, int>` reproduces the defect outside the loader. A local probe shows the payload shape matters: a nested composite `W5` (504 bytes) matches cleanly, `W5` plus one `int` (512 bytes) matches cleanly, while `W5` plus a `SourceLocation` (528 bytes), `W5` plus eight `int` fields, and `W5` plus `ToolOptions` (560 bytes) all report the false `NRQ3037`; flat `Big` structs with 200 `int` fields and a flat `BigDrop` with `List<int>` plus 64 `int` fields (~536 bytes) match cleanly, so the trigger is nested owned-aggregate payload complexity rather than a simple byte threshold.
- **Additional observed symptom:** replacing the generic `Result` with a non-generic enum `ProjectLoadOutcome { Loaded(LoadedProject), Failed(ProjectLoadError) }` compiles, but the compiled program crashes with an access violation (exit `-1073741819`) as soon as the enum is returned or matched. A minimal local `ProbeOutcome` with a `LoadedProject` payload crashed before any `print`, even when constructing and returning its small `Failed` variant. This suggests the large enum payload return/matching ABI also needs correction.
- **Technical requirements:** Exhaustiveness checking must recognize every declared enum variant regardless of payload size, ownership, or aggregate nesting. Matching, `switch`, and `is` lowering must move, borrow, and drop large owned payloads correctly, and returning or matching an enum with a large owned payload must not crash. The same program must behave identically on Windows x64 and other supported targets.
- **Expected API:** No new syntax or standard-library API is required. Existing `Result<T, E>`, `match`/`switch`/`is`, and enums with owned payloads should work for arbitrary user types.
- **Required semantics:** Exhaustive matches over enum variants are accepted whenever all variants are covered; non-exhaustive matches are still rejected with accurate `NRQ3037`; payloads are moved or dropped exactly once on all success, failure, and wildcard paths; borrowed pattern bindings in `is` remain non-owning; large enum return values are passed with correct ABI semantics across calls.
- **Integration requirements:** Once fixed and verified, replace the `is Result.Ok` / `is Result.Err` pattern tests in `tests/loader_test.nrqba` with direct `match (load_project(root))` arms over `Result.Ok` and `Result.Err`, and keep the public loader contract as `Result<LoadedProject, ProjectLoadError>`. Remove the workaround notes once the direct match runs cleanly.
- **Validation requirements:** Add a Nirqoba regression test matching `Result<ProjectModel, int>` and `Result<LoadedProject, ProjectLoadError>` (plus the minimal nested `W5`/`W6` probe shapes) with and without a `_` arm; add a runtime test that returns and matches a non-generic enum with a large owned payload on Windows x64; verify negation (missing a variant is still reported); confirm no crash and no `NRQ3037`; run `nirqoba check --warnings=all` and the complete Altair suite with the loader tests using `match`.
- **Affected Altair subsystem:** Manifest loader tests (`tests/loader_test.nrqba`), loader (`src/project/loader.nrqba`), semantic result (`src/project/semantic.nrqba`), and project model (`src/project/model.nrqba`); latent risk for any Altair module matching or returning an enum whose payload owns a large nested aggregate (`Result<ProjectModel, ...>`, `Result<LoadedProject, ...>`, and similar).
- **Current mitigation:** The loader retains its `Result<LoadedProject, ProjectLoadError>` contract. `tests/loader_test.nrqba` uses `is Result.Ok(project)` and `else if (... is Result.Err(error))` borrowed pattern tests instead of `match`/`switch`; this compiles, runs, and preserves the exact assertions. Phase 5 command code (`src/cli/commands.nrqba`, `src/platform/command.nrqba`, and similar modules) uses the same `is Result.Ok(...)`/`is Result.Err(...)` pattern for `Result<LoadedProject, ...>`, `Result<ProjectRoot, ...>`, and process results, and avoids `match` on large-payload `Result` values. The non-generic `ProjectLoadOutcome` alternative was tested and rejected because of the runtime crash. These `is` workarounds are confined to call sites and are removable once the compiler defect is fixed.
- **Dependencies:** Nirqoba enum exhaustiveness checker, pattern-matching lowering, CDMM ownership/drop generation, and large-aggregate return ABI on Windows x64.

---

## General language necessities & world-class features (beyond Altair)

These features are **not strictly blocking Altair**, but a mature, world-class systems and general-purpose language should have them (or is significantly better with them).

### Type system, memory safety & correctness

1. **Explicit lifetime parameters (`'a`) and generalized borrow provenance:** Returning references inside structs, zero-copy parsers, and lending iterators.
2. **Explicit `unsafe { ... }` blocks and `unsafe` functions/traits:** Quarantine raw pointer derefs, `memory.deallocate`, FFI calls, uninitialized memory, and manual `Send`/`Sync` claims.
3. **Formal memory model & aliasing specification:** Happens-before rules, data-race freedom, strict pointer provenance, `read_volatile`/`write_volatile`, interior mutability (`Cell`/`UnsafeCell`/`RefCell`).
4. **Generic Associated Types (GATs) & Higher-Kinded Types (HKTs).**
5. **Bottom / Never type (`!`):** Types `panic()`, `env.exit()`, `return`, `break`, `continue`, infallible `Result<T, !>`.
6. **Zero-Sized Types (ZSTs) & `PhantomData<T>`:** Typestate pattern, zero-cost capability tokens, variance markers.
7. **Complete overflow & numeric safety APIs:** `checked_*`, `wrapping_*`, `saturating_*`, `overflowing_*`, endianness conversions (`to_le_bytes`/`from_be_bytes`), bit ops (`count_ones`, `leading_zeros`, `trailing_zeros`, `rotate_left`, `swap_bytes`), `NaN`/Inf helpers, configurable debug overflow traps.
8. **Pointer arithmetic helpers & `MaybeUninit<T>`:** `ptr.add(n)`/`ptr.offset(n)`/`ptr.byte_add(n)`/`NonNull<T>`/`MaybeUninit<T>` (verified: `p + 1` on `ptr int` currently fails with `NRQ3015`).
9. **Flow-sensitive non-null / type narrowing on struct fields and pattern results.**
10. **Explicit `Copy` vs `Move` semantics** distinguishing cheap bitwise copies from owning aggregates.
11. **Refinement / contract annotations:** `requires`/`ensures`/invariants feeding static bounds-check elimination and formal verification.
12. **Octal (`0o77`) and hex-float (`0x1p4`) literals** (verified `0o77` fails with `NRQ2002`).

### Metaprogramming, reflection & compiler attributes

1. **Hygienic declarative & procedural macros** (`@derive(Debug, Clone, Eq, PartialEq, Ord, Hash, Default, Serialize, Deserialize)`).
2. **Compile-time reflection & type introspection** (fields, variants, attributes, sizes, alignments).
3. **Full compiler attribute set:** `@deprecated`, `@inline(always | never)`, `@cold`, `@likely`/`@unlikely`, `@must_use`, `@align(N)`, `@packed`, `@repr(transparent)`, `@repr(int32)`, `@export_name`, `@link_name`, `@section`, `@test`, `@bench`, `@allow`/`@warn`/`@deny`.
4. **Portable SIMD vector types & intrinsics:** `f32x4`, `f32x8`, `f64x4`, `i32x4`, `i32x8`, `u8x16`/`u8x32`, shuffles, FMA, reductions, masks.
5. **Inline assembly (`asm`)** for kernels, lock-free primitives, crypto, and hardware access.
6. **Compile-time resource embedding (`embed_bytes` / `embed_string`).**

### Concurrency, generators & effect contracts

1. **Synchronous generators (`yield`).**
2. **Full async ergonomics:** `async` closures, `async` trait/interface methods, `AsyncIterator`, cancellation tokens, structured `select`/`join`/`try_join`/`race`, native non-blocking I/O reactor (`IOCP` / `io_uring` / `epoll` / `kqueue`).
3. **Compile-time effect/capability contracts:** pure functions, `no_alloc`, `no_gc` (zero GC IR guarantee for real-time/audio/game loops), `no_panic`, `const`.
4. **Deterministic concurrency testing / loom-style model checker.**

### Syntax & ergonomics polish

1. **Null-coalescing (`??`) and optional chaining (`?.`)** (verified missing: `NRQ2002`).
2. **Range operators (`..`, `..=`) and slice syntax (`arr[1..4]`)** (verified missing: `NRQ2002`).
3. **`errdefer` cleanup statement (Zig-style)** — run cleanup only on `Err` return.
4. **Unified method-call syntax / extension methods** (`xs.push(v)` instead of `list.list_push<T>(&xs, v)`).
5. **Selective & grouped imports** (`import std.collections.{List, HashMap};`) and nested module trees (`module foo::bar;`).
6. **Tuple structs, unit structs & parameter destructuring.**
7. **Built-in `unreachable()`, `todo()`, `unimplemented()`, `debug_assert()`.**
8. **Doc comments (`///`, `//!`) as AST nodes** with executable doctests.
9. **Spaceship operator (`<=>`) & compound power assignment (`**=`).**
10. **Nested block comments (`/* /* ... */ */`).**
11. **`matches(expr, pat)` helper** and range/or/nested/tuple `match` arms.

### FFI, interop & deployment targets

1. **C++ interoperability & header binding generator (`bindgen`).**
2. **Shared library / DLL authoring (`cdylib` / `staticlib`)** with stable C ABI & panic-across-FFI guards.
3. **Closure-to-C-callback trampolines** (userdata/context helpers).
4. **`no_std` / freestanding / embedded targets:** bare-metal, custom panic handler, custom global allocator, WASM/WASI, ARM64, RISC-V.
5. **First-class tensors, autodiff & GPU compute runtime** (aligned with Nirqoba's post-v1.0 roadmap).

### Broader standard library (non-Altair domains)

1. **Arbitrary-precision & scientific math:** `BigInt`, `Decimal`, `Complex<T>`, `Matrix`, linear algebra, FFT, statistical distributions, PRNG state serialization.
2. **Full i18n & calendar support:** IANA tzdata, DST, locale formatting/collation, full Unicode tables.
3. **Web/server/distributed protocols:** HTTP/1.1/2/3 server & client frameworks, WebSockets, gRPC, QUIC, SMTP, MIME, IP/CIDR, routing.
4. **Additional serialization formats:** YAML, XML, CSV, CBOR, MessagePack, Protobuf, Cap'n Proto.
5. **Database & storage drivers:** bundled SQLite, PostgreSQL, MySQL, Redis, embedded KV.
6. **Extended cryptography:** AES-GCM, ChaCha20-Poly1305, X25519, RSA, ECDSA, Argon2/scrypt/PBKDF2, X.509.
7. **Cross-platform multimedia & UI:** Linux/macOS windowing, GPU, audio, font, image parity.
8. **Specialized data structures:** rope, radix tree/trie, union-find, skip list, Bloom filter, interval tree, arena-backed graphs.

### Ecosystem maturity, quality & governance

1. **Formal language specification & versioned editions** with automated migration (`nirqoba fix`).
2. **Debug Adapter Protocol (DAP) & IDE tooling** (breakpoints, watch, borrow/lifetime inlay hints, macro expansion, refactorings).
3. **Coverage-guided fuzzing (`nirqoba fuzz`), property testing & mutation testing.**
4. **Performance profiling & observability** (allocation tracker, GC pause histogram, flamegraphs, compile-time pass profiler).
5. **Reproducible & hardened compiler builds** (no leaked host paths, SBOMs, signed releases, stack canaries, CFI/CET, ASLR/DEP defaults).
6. **Cross-platform CI conformance matrix** guaranteeing stdlib parity across Windows/Linux/macOS/ARM64/WASM.

---

## Priority waves for Nirqoba

| Wave | Unlocks | Key Nirqoba Capabilities |
|---|---|---|
| **Wave 1 — Altair Core Foundation** | Altair Phases 01–08 | `io` (`stdout`/`stderr`/streams), `process` (argv/pipes/timeout/kill-tree), `fs`/`file` unification + atomic write + file lock + bulk bytes, `env` completion, `crypto` (SHA-256/BLAKE3/CSPRNG), `@cfg`, generic type inference, `where A + B`, inherent `impl<T>` & `static` struct methods |
| **Wave 2 — Build Engine & Packages** | Altair Phases 09–18 | `thread` + `sync` + `atomic` + `Send`/`Sync`, `HashMap`/`Set` auto-growth + keyed hash, `BTreeMap`/`VecDeque`/`BinaryHeap`/`BitSet`/`StringInterner`, recursive ADTs/structs, owned/boxed interface returns, `?` `From` conversion, `net`/`tls`/`http`, `compress`/`archive` (safe tar/zip), `toml`, lossless `json`, `glob`/`regex`, `path` completion, `--message-format=json` & `--emit=dep-info` |
| **Wave 3 — Cross-Platform, Security & Scale** | Altair Phases 19–25 | Linux/macOS/ARM64 runtime & stdlib parity, `signal`, `watch`, `dynlib`, `sys`, `fmt`/Unicode/`string_builder`, `Duration`/`Instant`/ns, incremental compilation inside `nirqoba`, Ed25519 signing, `test`/`bench`, `fmt`/`lsp`/`lint`/PDB/DWARF, `loop`/`protected`/`io` diagnostic cleanup |
| **Wave 4 — World-Class Language Horizon** | Ecosystem Excellence | Lifetimes `'a`, `unsafe {}`, macros + `@derive`, reflection, `comptime`/`const fn`, GATs/`!` type/`MaybeUninit`/`ptr` ops, `errdefer`/generators/SIMD/inline `asm`, `no_std`/WASM, C++ interop/`bindgen`, tensors/autodiff/GPU compute, formal spec & editions, fuzzing/sanitizers/DAP |

---

## Deferred roadmap work

These items are planned for later phases and are not blocked by the capabilities above unless noted.

- Project commands `init` and `new` are implemented in Phase 7 (validated scaffolding of `build.altair` and `src/main.nrqba`, derived or explicit names, overwrite refusal, partial-write cleanup). The `plan` command is also implemented as inspection-only planning.
- Remaining CLI commands listed in the README (`check`, `test`, `add`, `update`, `tree`, `package`) are not registered yet.
- Remote/shared caches, dependency management, workspace management, parallel execution, packaging of dependency archives, and external-language toolchains beyond the scoped external-task diagnostics. Phase 5 implements sequential execution for Nirqoba projects (`build`, `run`, `clean`), including source discovery, compiler invocation, output verification, safe cleaning, and plan dry-run rendering. Phase 6 implements project-local incremental builds: deterministic content-based task fingerprints, versioned `.altair/build-state.txt` state with safe recovery, verified up-to-date reuse with per-task rebuild reasons, incremental summary reporting, `build --clean`, and state cleanup preserving unrelated data. Phase 7 adds Debug/Release and custom profiles, output filename/directory, validated compiler/linker options, module paths, library forwarding, host checks (`PLAN004`/`PLAN005`), stale-artifact removal on every failure path, fingerprint v2, the six-command CLI, standalone Windows packaging/install/PATH scripts, example projects, the acceptance suite, and the ten-scenario benchmark. Language-level import tracking remains blocked on compiler dep-info (§5.2); library artifact creation and scripting remain blocked as described in the Phase 7 update above; no remote cache or parallelism is claimed.
