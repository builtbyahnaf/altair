# Design Decisions

This document records decisions made during Phase 1 and the reasoning behind
them. Each entry is a durable constraint unless superseded explicitly.

## D-001: Nirqoba-only product implementation

**Decision:** Altair's implementation is Nirqoba. External compilers and tools
are invoked as processes; operating-system calls are confined to explicit
platform boundaries.

**Reason:** Altair is the build infrastructure companion for Nirqoba. Switching
implementation language for convenience would violate the project's core rule
and fragment maintenance.

## D-002: Manifest is `build.altair`, not TOML

**Decision:** The project manifest filename is `build.altair` in the `.altair`
DSL. `Nirqoba.toml` remains only the Nirqoba compiler's own build manifest for
building Altair itself.

**Reason:** Altair is intended to have one declarative DSL for project
configuration and build descriptions. A TOML manifest would split configuration
across two formats and contradict the DSL direction. The filename is centralized
in `src/core/config.nrqba` and `src/project/layout.nrqba`.

**Status:** Filename and layout implemented; grammar formalized in Phase 2.

## D-003: No Win32 FFI for standard streams

**Decision:** `src/platform/console.nrqba` delegates to Nirqoba 1.1's portable
`io.write_stdout` and `io.write_stderr` rather than calling Win32 directly.

**Reason:** The earlier Win32 FFI implementation was a temporary boundary for a
missing standard-library capability. Nirqoba 1.1 ships `io`, so the FFI was
removed while keeping the `console` interface unchanged.

## D-004: Process execution goes through one boundary

**Decision:** All external process execution goes through
`src/platform/command.nrqba`, which takes a program and an explicit argument
vector, captures stdout and stderr separately, and returns `CommandResult` or a
structured `CommandError`.

**Reason:** No shell strings, consistent error mapping, and one place to adapt
when the underlying process API changes. `src/toolchain/compiler.nrqba` uses
this boundary rather than `process` directly.

## D-005: Command identity is copied into invocations

**Decision:** `Invocation` carries `CommandId` (a flat value) rather than a
borrowed `CommandInfo` reference.

**Reason:** Parsed invocations must be freely storable and passable without
borrow escape or owned-struct copy aliasing. Static command metadata remains in
the registry and is looked up by `CommandId`.

## D-006: Diagnostics own their text and render through a borrow

**Decision:** `Diagnostic` owns its message, file, and hint strings. Rendering
takes `borrow ptr Diagnostic`, so the same diagnostic can be rendered
repeatedly without copying.

**Reason:** Diagnostics are produced in many layers and need stable ownership;
borrowed rendering avoids unnecessary copies while keeping the value reusable.

## D-007: Exit codes derive from diagnostic codes

**Decision:** `exit_code_of(code)` in `src/core/diagnostic.nrqba` maps
diagnostic codes to exit codes. CLI usage codes map to 2, not-implemented to 3,
and unknown codes to 70.

**Reason:** Exit-code behavior stays consistent across parser, dispatch, and
future subsystems and cannot silently report success for an unknown failure.

## D-008: Unsupported commands fail explicitly

**Decision:** Registered but unimplemented commands report `CLI010` on stderr
and exit with code 3. They never print success output.

**Reason:** Placeholder success responses are prohibited. The command surface
can be advertised without pretending capability exists.

## D-009: Nirqoba unqualified imports

**Decision:** Modules import stdlib symbols unqualified and use qualification
only to resolve a real name collision (for example `path.join` when `string` and
`path` are both imported).

**Reason:** Follows the canonical Nirqoba 1.1 style and keeps the warning-clean
check meaningful (`nirqoba check --warnings=all --warning-confirm=never`).

## D-010: Version parsing is numeric, not lexical

**Decision:** `src/core/version.nrqba` parses versions into numeric components
and compares them numerically; missing patch components default to zero and
optional `-label` suffixes are preserved for display.

**Reason:** Lexical comparison orders `0.1.10` before `0.1.2` and cannot compare
compiler versions against minimum requirements reliably.

## D-011: Host target fact is declared behind an interface

**Decision:** `src/platform/host.nrqba` is the single place that names the
verified target triple `x86_64-pc-windows-msvc`.

**Reason:** Nirqoba 1.1 exposes no compile-time target query to user code.
Centralizing the declaration avoids scattering platform assumptions and limits
the change when a target query becomes available or additional hosts are
verified.

## D-012: Manifest fingerprinting is grammar-agnostic

**Decision:** `src/project/manifest.nrqba` loads raw manifest text and computes
SHA-256 over its exact bytes without interpreting the DSL.

**Reason:** Build and cache subsystems need a reproducible identity for manifest
state independent of parser representation. Parsing is added separately in
Phase 2 and does not replace the fingerprint.

## D-013: Lexical path normalization is not existence validation

**Decision:** Layout and path helpers are pure lexical operations. Filesystem
existence checks are performed only by operations that need them (`discovery`,
`load`, `sources`).

**Reason:** A normalized path need not exist; conflating the two leads to
incorrect rejection of paths and accidental working-directory dependence.

## D-014: No working-directory assumptions in project code

**Decision:** Project operations take an explicit start/root path. They never
fall back to the process working directory implicitly.

**Reason:** Build behavior must be reproducible regardless of where the CLI is
invoked from. The caller resolves the working directory once at the CLI
boundary.

## D-015: Tokens use a flat kind enum plus payload fields

**Decision:** `TokenKind` has no payloads. Token text, parsed numeric values,
offsets, line, and column live in the `Token` struct fields.

**Reason:** Nirqoba payload-enum equality is not reliable for this use, and flat
tokens are simpler to store, compare, copy, and inspect. Helper constructors
keep token creation consistent.

## D-016: AST nodes live in a flat arena addressed by handles

**Decision:** `AstDocument` stores declaration and value nodes in parallel
owned lists. Nodes reference each other through zero-based `int32` handles with
`AST_NONE = -1`, including root lists, child lists, and array items.

**Reason:** This avoids recursive enum payloads and nested ownership, keeps the
AST trivially inspectable and traversable, and preserves stable node identity
for diagnostics and later semantic analysis.

## D-017: Parsing never throws and always makes progress

**Decision:** The parser records structured diagnostics and recovers at
declaration boundaries or balanced delimiters. Nesting is bounded by
`PARSER_DEFAULT_MAX_DEPTH = 64`; exceeding it reports `PARSE008` and skips the
body without recursing.

**Reason:** One malformed declaration must not hide independent errors later in
the file, and pathological nesting must not exhaust the stack. Recovery
preserves the intended final AST shape, using `AST_NONE` for missing values
rather than inventing values.

## D-018: Frontend diagnostics are merged in stable source order

**Decision:** `frontend.parse_source` combines lexical and syntax diagnostics
into one list sorted by `(line, column)`. Equal locations keep lexical
diagnostics before parser diagnostics.

**Reason:** Callers should consume one deterministic diagnostic stream
regardless of which frontend stage produced each error. A stable order makes
tests exact and output repeatable.

## D-019: Canonical AST rendering is explicit about missing values

**Decision:** `ast_render.render` emits two-space indentation, one declaration
per line, always-multiline blocks, single-line arrays, and escaped strings. A
property without a value renders as `<missing>`.

**Reason:** Tests need a deterministic structural snapshot independent of
original whitespace and comments. Rendering `<missing>` makes recovery state
visible instead of disguising it as an empty value.

## D-020: Parser borrow workaround is temporary and tracked

**Decision:** The parser declares token-list parameters as `borrow mut ptr`
even though it never mutates tokens. This works around a Nirqoba compiler
defect in which recursive functions forwarding an immutable borrow parameter
fail borrow-summary checking at call sites.

**Reason:** The workaround keeps the parser correct and testable without
changing the token model. It is isolated to internal parser signatures and is
recorded in `docs/TODO.md`; the parameter type must return to an immutable
borrow once the compiler defect is fixed and verified.

## D-021: Manifest paths are resolved lexically against the project root

**Decision:** `src/project/paths.nrqba` resolves manifest paths purely
lexically against an explicit project root. Relative paths are normalized and
joined to the root and may not escape it; drive-absolute and complete UNC paths
are accepted deliberately and keep their own roots. Root-relative and
drive-relative forms are rejected. `resolve_path` rejects wildcards while
`resolve_pattern` allows `*` and `?`. Filesystem existence is checked only by
separate `resolved_exists`, `resolved_is_file`, and `resolved_is_dir` helpers,
which semantic validation never calls.

**Reason:** Manifest interpretation must not depend on the process working
directory, and configuration validity must not depend on whether generated or
not-yet-created paths exist. Keeping resolution pure makes path testing
deterministic and keeps filesystem probing out of semantic analysis.

## D-022: Frontend diagnostics short-circuit semantic analysis

**Decision:** `semantic.analyze_source` runs the frontend first. When any
lexical or syntax diagnostic is reported, it skips semantic analysis and
returns those diagnostics with an empty model, `has_project = false`, and
`valid = false`. A clean parse proceeds to `semantic.analyze`. Invalid
manifests still produce a partial model, with model fields defaulted or empty
where validation failed, and `valid` reflects whether semantic diagnostics are
empty.

**Reason:** Deriving semantic errors from an incomplete AST produces
misleading secondary noise. A partial model lets callers and tests inspect
independent valid declarations, while the explicit `valid` flag prevents
planning code from mistaking an invalid manifest for a usable one.

## D-023: Duplicate declarations keep the first occurrence

**Decision:** Within a containing block, each known property or block is
allowed once. The first occurrence is validated and modeled; later occurrences
report `SEM006` (property) or `SEM007` (block) with a hint naming the first
location and are skipped. Accepted profiles, dependencies, external language
configurations, and path entries preserve declaration order. Known names used
with the wrong declaration form, and nested `project` declarations, report
`SEM013`.

**Reason:** First-occurrence semantics make diagnostics deterministic and
avoid ambiguous merging of conflicting values. Preserving declaration order
keeps models faithful to the manifest and stable for later planning.

## D-024: Output configuration has explicit defaults

**Decision:** Every `output` property is optional. `default_output(root)`
supplies `Executable`, `default_output_directory(root)` (the `build`
directory resolved against the project root), `[windows]`, and `[x64]`.
`kind` accepts `executable`, `static-library`, or `shared-library`;
`platforms` and `architectures` accept non-empty unique identifier arrays from
fixed choices; `directory` is a non-empty literal path resolved with
`resolve_path`.

**Reason:** A manifest can omit output configuration and still receive one
well-defined, root-relative target configuration, while explicit output
settings stay fully typed in the project model.

## D-025: Manifest text loading is split from fingerprinting temporarily

**Decision:** `src/project/manifest_text.nrqba` owns verbatim manifest reading
and read-error descriptions. `manifest.load` composes `manifest_text.load_text`
with SHA-256 hashing and keeps its public API. `loader.load_project` composes
`manifest_text.load_text` with semantic analysis, so `LoadedProject` currently
has no manifest fingerprint.

**Reason:** Combining the standard `hash` module imported by `manifest.load`
with the semantic analyzer graph triggers Nirqoba's generic-instantiation limit
(`NRQ3041`). Splitting text reading avoids duplicating file access and keeps
the loader usable while the compiler defect is open. This is a temporary
architectural workaround recorded in `docs/TODO.md`; once `NRQ3041` is fixed
and verified, the loader must restore fingerprinting and the split should be
removed or justified again.

## D-026: The project model retains its own source-location metadata

**Decision:** `model.SourceLocation` stores `present`, one-based `line`, and
one-based `column`. `ProjectModel` records the project block location and the
description property location; `ProjectIdentity` records declared `name`,
`package`, and `version` locations; and each model component records its
declaration location. Defaults and fields whose declarations were absent or
invalid leave `present = false`. `semantic` maps AST locations into this type
at model construction.

**Reason:** Later phases must be able to report actionable diagnostics from
model data without traversing AST handles or depending on parser internals.
A small model-owned location type preserves that boundary and keeps synthetic
defaults distinguishable from manifest declarations.

## D-027: Build tasks separate construction from execution

**Decision:** Phase 4 generates explicit, typed `TaskSpec` values with stable
IDs, labels, kinds, inputs/excludes, outputs, manifest locations, and explicit
dependency IDs. Every generated task has `execution_supported = false` and every
plan has `plan_only = true`. Graph and planner modules never spawn processes or
modify artifacts.

**Reason:** Planning correctness can be tested and inspected independently of
execution. An explicit execution flag prevents a later executor from silently
running tasks that were only planned, and an extensible task kind vocabulary
lets new language or asset steps be added without reshaping graph storage.

## D-028: Build graph storage uses flat columns with sorted task rows

**Decision:** `TaskTable`, `BuildGraph` adjacency, and `BuildPlan` task storage
use parallel flat columns of already-instantiated element types
(`string_owned`, `int`, `bool`, `Diagnostic`). Occupied task rows remain
contiguous and sorted by task ID. `BuildGraph` stores prerequisite and dependent
adjacency in flat `items/start/len` columns. Value types (`TaskSpec`,
`PlanTask`) are reconstructed on demand.

**Reason:** Additional `List<NewStruct>` instantiations alongside the semantic
analyzer trigger Nirqoba's generic-instantiation limit (`NRQ3041`, see
`docs/TODO.md` §5.7). Flat columns avoid the compiler defect while preserving
deterministic lookup/order and a public value API that can be replaced when the
compiler is fixed. Keeping occupied rows sorted means ordering never depends on
insertion history.

## D-029: Planner order is deterministic Kahn min-heap by task ID

**Decision:** `planner.plan_project` resolves target/profile options explicitly
(`PLAN001`-`PLAN003`), builds the task graph, validates structure and cycles,
and computes topological order with Kahn's algorithm using a min-heap keyed by
task ID. Ties are always broken by the smallest task ID.

**Reason:** Build plans must be reproducible and explainable. A deterministic
tie-break makes repeated planning and tests stable even when tasks have no
dependency relationship. Invalid inputs, targets, and profiles fail before a
plan is returned, with diagnostics pointing at the declaring location.

## D-030: Plan rendering is a pure text view separate from plan data

**Decision:** The planner produces plain `BuildPlan` values. Rendering to
human-readable text lives in `src/build/plan_render.nrqba`, performs no I/O or
process work, and labels the output as inspection-only with planned-only tasks
and a no-artifacts footer.

**Reason:** Tests inspect plan values directly instead of parsing strings, and
rendering cannot be mistaken for build output. Keeping rendering pure makes its
output deterministic and easy to test.

## D-031: Sequential execution validates preflight before any side effect

**Decision:** `executor.execute_plan` runs tasks one at a time in deterministic
plan order using flat state columns (`pending`, `running`, `succeeded`,
`failed`, `skipped`). Preflight rejects unsupported task kinds (`EXEC001`) and
unsafe output layouts (`EXEC002`) before creating directories, removing files,
or spawning processes; preflight failure leaves every task pending. A failed or
skipped task marks all dependents skipped.

**Reason:** Execution must be explainable and must not partially mutate a
project when the plan cannot be executed safely. Deterministic plan order
already guarantees prerequisites complete before dependents, so sequential
execution preserves dependency correctness without introducing concurrency yet.
Flat columns keep the executor within Nirqoba's generic-instantiation budget
(`NRQ3041`).

## D-032: The Nirqoba backend uses verified flags and a verify-only link task

**Decision:** `src/toolchain/nirqoba_backend.nrqba` discovers regular files
matching include patterns minus excludes in `glob.glob_many` order, then runs
`nirqoba build <sources...> -o <artifact>` with verified options only (`-O0`,
`-O2`, `-Os`, `--debug`) followed by explicit manifest `compiler.options`.
Arguments are passed as an explicit vector through `src/platform/command.nrqba`
with the project root as working directory and no shell. Because `nirqoba
build` is whole-program compile-and-link, the plan's `link` task verifies the
resulting artifact instead of invoking a separate linker.

**Reason:** The backend must only emit compiler flags that have been verified
against the installed Nirqoba toolchain, and must never construct shell
strings. Keeping a distinct link/verify step preserves the plan model without
pretending a separate linker exists.

## D-033: Failed builds never leave a stale artifact and outputs stay contained

**Decision:** Before compilation the executor creates the output directory
safely and removes any pre-existing artifact, so a failed build cannot leave an
older artifact looking current. Output directories must be strict descendants
of the project root and the artifact must stay inside the output directory
(`output_safety.nrqba`). `clean` applies the same policy and refuses unsafe
paths; a missing output directory is a successful no-op.

**Reason:** Stale artifacts are a correctness bug, and manifest paths are
untrusted input. Sharing one lexical safety policy between build and clean
prevents a hostile or malformed manifest from directing deletion at the project
root, a parent, or an unrelated absolute path.

## D-034: CLI requests separate pure evaluation from stream-preserving execution

**Decision:** Parsed commands with options or program arguments carry an owned
`CommandRequest { id, target, profile, dry_run, program_args }`. Bare commands
use `Invocation.Run(CommandId)`; option-bearing commands use
`Invocation.RunRequest(CommandRequest)`. Everything after `run --` is preserved
verbatim as program arguments. `dispatch.evaluate` stays pure and reports that
implemented commands require execution; `dispatch.execute` invokes
`commands.execute_command`, which returns separate stdout/stderr text and an
exit code. Compiler and program output are appended verbatim to their streams;
a non-zero child exit becomes the command exit code with `EXEC009`.

**Reason:** Pure evaluation makes CLI dispatch testable without side effects,
while returning separate streams preserves compiler diagnostics and program
output exactly. Passing arguments after `--` verbatim lets programs receive
option-looking flags such as `--help` without the CLI misinterpreting them.

## D-035: Incremental fingerprints are deterministic content-based SHA-256 streams

**Decision:** `src/build/fingerprint.nrqba` computes each task fingerprint as a
SHA-256 hex digest over a canonical stream beginning with
`altair-task-fingerprint-v1` and a per-purpose domain (`task-discovery-v1`,
`task-compile-v1`, `task-link-v1`, `task-aggregate-v1`,
`discovery-output-v1`). Fields are named and length-prefixed; lists carry a
count and per-item lengths; absent values use an explicit absent marker;
source inputs are identified by SHA-256 of current file content (with
`missing`/`unreadable:<code>` markers), never timestamps or sizes alone. Every
fingerprint includes task/plan/manifest/target/profile/compiler/host/output
context and upstream dependency IDs plus fingerprints. No time or random data
is included.

**Reason:** Reuse decisions must be reproducible and collision-resistant across
runs and independent of filesystem timestamps. Length-prefixing and explicit
absent markers prevent ambiguous concatenation and distinguish missing from
empty. Per-domain streams prevent one task's digest from being accepted as
another kind of task's digest. Because `nirqoba` emits no dep-info, compile
fingerprints hash all discovered sources; this is coarse but correct and is
explicitly not language-level import tracking.

## D-036: Build state is a versioned, strictly validated project-local text file

**Decision:** Persistent state lives at `<project_root>/.altair/build-state.txt`
in a fixed line-oriented format with escaped values, a version header
(`altair-build-state 1`), a project/root/target/profile association header,
and one record per task (`task`, `fingerprint`, `status`, `output`,
`output_hash`, `output_size`, `message`, terminated by `end`). `load_state`
validates the version before structure, then field order, hex digests,
duplicate task IDs, association, and terminators, classifying files as usable,
malformed, outdated, mismatched, or unreadable. `save_state` writes a sibling
`.tmp` file and replaces the state with `fs.rename` after checking all paths
are strictly inside the project root; failures clean up the temp file. State
records only Altair's task data; `clean_state` removes only Altair's state
files and removes `.altair` only when empty.

**Reason:** Text avoids JSON floating-point precision concerns, is inspectable,
and allows strict validation. Treating any malformed/outdated/mismatched state
as unusable and rebuilding is safe and self-healing. Temp-write plus rename
prevents interrupted writes from corrupting a previously valid state file. A
project-local file avoids sharing state between machines or unrelated
projects, and state-only cleanup preserves user data in `.altair`.

## D-037: Incremental reuse requires verified state and outputs, never prior success alone

**Decision:** `execute_plan_incremental` computes current fingerprints in plan
order and marks a task `up-to-date` only when a usable prior record has status
`success`, an identical fingerprint, and all recorded outputs still exist with
the recorded size and SHA-256 and remain within the output safety policy.
Otherwise the task rebuilds with an explicit reason (`clean build requested`,
`no prior build state for task`, malformed/outdated/association reasons,
`fingerprint changed`, `prior build failed or was incomplete`, or missing/
changed artifact reasons). Stale artifacts are removed before compile; failed
or skipped tasks are recorded as non-success; dependents of failed tasks are
skipped; records are written only after success and output verification; state
is saved only when changed or unusable and a save failure reports `EXEC010`.
Orphan records for tasks absent from the current plan are dropped on rewrite.

**Reason:** Trusting fingerprints or prior success blindly would reuse missing
or tampered artifacts. Keeping `execute_plan` unchanged preserves Phase 5
behavior and tests, while the incremental path shares the same preflight and
execution semantics. Reasons make rebuild decisions explainable and testable,
and dropping orphans prevents stale state growth.

## D-038: CLI exposes incremental behavior without changing Phase 5 task output

**Decision:** `altair build` and `altair run` use
`execute_plan_incremental`; only `build` accepts `--clean`. Build output keeps
`task <id>: <state> - <message>` lines, appending
` (rebuild reason: <reason>)` when a reason exists, followed by
`incremental summary: executed <X>, up-to-date <Y>, skipped <Z>, compiler launches <N>`.
`run` prints no summary. `clean` removes the output directory and then Altair's
state files, printing `removed build state` only when state existed, while
leaving sources and unrelated files (including unrelated `.altair` files)
untouched. `--dry-run` and non-incremental error behavior are unchanged.

**Reason:** Existing Phase 5 substrings and stream behavior stay stable while
making incremental decisions visible. Restricting `--clean` to `build` avoids
ambiguous semantics on `run` and `clean`. Preserving unrelated `.altair` files
makes cleanup safe for future project-local metadata.

## D-039: Fingerprints are computed in-graph without new generic list element types

**Decision:** Fingerprint context and state are passed as flat owned lists of
already-instantiated types (`string_owned`, `int`, `bool`), consistent with
Phase 4/5 flat-column storage. No new `List<NewStruct>` instantiation is added
to the analyzer graph. Performance work is limited to avoiding compiler
launches and unnecessary state writes; unchanged rebuilds still hash current
source content because no dep-info exists.

**Reason:** Nirqoba `NRQ3041` remains open and constrains new generic
instantiation in the main graph. Avoiding compiler launches is the dominant
real saving (verified by the benchmark), while speculative hashing shortcuts
could compromise invalidation correctness.

## D-040: Incremental behavior is verified with unit, real-compiler, CLI, and benchmark suites

**Decision:** Phase 6 adds `tests/fingerprint_test.nrqba`,
`tests/build_state_test.nrqba`, and `tests/incremental_test.nrqba` (a real
multi-module Nirqoba project compiled through the actual compiler across
scenarios A–Q), extends `scripts/smoke.ps1` to 31 executable checks, and adds
`scripts/benchmark.ps1` covering initial, unchanged, single-file change,
multi-dependent change, `build --clean`, and clean-then-build scenarios with
recorded single-run timings and output verification.

**Reason:** Incremental correctness depends on real filesystem, compiler, and
state interactions, so layout/unit tests alone are insufficient. Exercising the
compiled executable catches CLI parsing/stream/exit behavior, and recording
benchmark counts (executed/up-to-date/skipped/compiler launches) provides
reproducible regression evidence rather than unverified performance claims.

## D-041: Declared profiles take precedence over built-in debug/release profiles

**Decision:** The manifest `profiles` schema keeps `optimization`, `debug_info`,
`compiler_options`, and `linker_options`. If the requested profile is declared,
it is applied exactly as declared. Otherwise the names `debug` (optimization
`none`, `debug_info = true`, no extra compiler options) and `release`
(optimization `speed`, `debug_info = false`, compiler option
`--ipo=aggressive`) resolve to built-in definitions. Any other name reports
`PLAN002` at the project block with a `profile_hint` that lists declared
profiles plus any undeclared built-in names. An invocation without `--profile`
still applies nothing and leaves the plan profile empty.

**Reason:** Built-ins make `altair build --profile debug|release` useful without
boilerplate while keeping manifests authoritative when they define their own
profiles. Deterministic hint text makes unknown-profile failures actionable and
testable.

## D-042: Compiler options are restricted to verified self-contained Nirqoba flags

**Decision:** `compiler.options` and profile `compiler_options` accept only
verified single-token Nirqoba 1.1 flags (`-O0`/`-O1`/`-O2`/`-O3`/`-Os`/`-Oz`,
`--fast-math`, `--inspect-cdmm`, `--debug`, `--debug-enabled`,
`--pgo-generate`, `--native`, `--verbose`, `--no-warnings`, `--remarks`, and
validated `--opt-level=`, `--ipo=`, `--pgo-cold=`, `--target-profile=`,
`--warning-level=`, `--warning-confirm=`, `--pgo-use=`, `--pgo-sample=`,
`--remarks=`, `--warnings=` families). Empty entries report `SEM010`. Unsupported
flags, separated-value flags (`--target <v>` and friends), and flags controlled
by Altair (`-o`, `--out-dir`, `--emit`, `--module-path`, `--link-lib`,
`--link-arg`) report `SEM014` with a hint. Dedicated manifest settings are used
for output, module paths, and libraries.

**Reason:** Forwarding arbitrary strings could silently override output or
module configuration or pass flags the verified compiler does not support.
Restricting to self-contained verified flags keeps argument construction safe
and diagnosable without needing value pairing in a string array.

## D-043: Dedicated manifest settings for output filename, module paths, and libraries

**Decision:** Add `output.filename` (safe basename only: non-empty, no
directory separators, no control/`<>:"|?*` characters, no leading/trailing
spaces, no trailing dot, not a reserved Windows device name), which overrides
default artifact naming. Add `compiler.module_paths` (manifest-relative or
absolute directories resolved lexically and forwarded as repeated
`--module-path <dir>`) and `linker.libraries` (plain library names or
separator-containing paths resolved as paths, forwarded as repeated
`--link-lib <lib>`). `linker.options` entries are forwarded as repeated
`--link-arg <entry>` pairs. Nirqoba 1.1 has no verified library
search-directory flag, so none is invented.

**Reason:** These cover real production configuration with dedicated,
validated fields instead of raw compiler/linker flags. Basename-only filenames
prevent path traversal and keep the artifact inside the planned output
directory.

## D-044: Planning rejects non-executable output kinds and host-incompatible targets

**Decision:** `plan_project` reports `PLAN004` when `output.kind` is not
`executable`, and `PLAN005` when `output.platforms`/`output.architectures` do
not contain the running host tokens (`windows`, `x64` on the verified host).
Both fail the plan with exit code 1 before any task is generated or executed.

**Reason:** The verified Nirqoba 1.1 workflow compiles and links whole-program
executables for the running host only; archive creation is not verified and
duplicate object linking fails. Failing at planning makes the limitation
explicit rather than producing a misleading executable or an obscure backend
error.

## D-045: Lifecycle hardening and fingerprint version v2

**Decision:** The lifecycle is `Manifest → Load → Parse → Validate →
Configure → Plan → Execute → Verify → Report`. Any stale artifact is removed
before compilation on every failure branch so `altair run` can never execute an
older executable after a failed build. Fingerprint version is bumped to v2 to
include `compiler.module_paths` and `linker.libraries` (while the state header
remains `altair-build-state 1`), and the selected profile, output filename, and
options remain part of fingerprints and build-state association.

**Reason:** A failed compile must be observable as a failed build, not masked by
a previously valid artifact. Every build-affecting setting must invalidate
affected tasks or stale artifacts could be reused.

## D-046: CLI registry completes init, new, and plan with honest scaffolding

**Decision:** The six-command registry (`init`, `new`, `build`, `plan`, `run`,
`clean`) marks every command implemented. `plan` is inspection-only and rejects
`--dry-run`/`--clean` with `CLI004`; missing option values stay `CLI005`.
`init [--name <name>] [directory]` initializes an existing directory (or the
current one) and `new [--name <name>] <directory>` requires a new directory.
Scaffolding derives a sanitized name from the directory basename when `--name`
is absent, validates explicit names strictly, writes `build.altair` (declaring
`debug`/`release` profiles and output directory `build`) plus
`src/main.nrqba`, validates the generated manifest before writing, refuses to
overwrite existing files, and cleans up partial writes on failure. Missing
arguments report `CLI007` (exit 2); scaffold failures report `CLI008` (exit 1).
`CLI010` remains mapped to exit 3 but no command emits it.

**Reason:** Real scaffolding is more useful and honest than an unimplemented
stub, and validating the generated manifest plus refusing overwrites keeps it
safe. Keeping `CLI010` defined preserves the stable diagnostic mapping for
future planned commands.

## D-047: Windows distribution uses verified packaging, isolated PATH tests, and explicit permission handling

**Decision:** `scripts/package.ps1` builds through `scripts/build.ps1`, copies
`altair.exe`, `README.md`, and `LICENSE` into `dist/`, writes
`dist/SHA256SUMS.txt`, verifies `--version` against `Nirqoba.toml`, and git
ignores `dist/`. `scripts/install.ps1` defaults to
`C:\Program Files\Altair`, checks writability of the target or nearest existing
parent, reports permission failures with an elevation or per-user
(`$env:LOCALAPPDATA\Programs\Altair`) hint instead of elevating silently,
stages replacement via a temporary sibling file, verifies `--version`, and
idempotently updates `User` or `Machine` PATH unless `-NoPath`.
`scripts/verify-install.ps1` checks the executable, version, help commands,
and PATH resolution when resolvable. `scripts/uninstall.ps1` removes only
`altair.exe`, removes the directory only when empty, preserves unrelated files,
and updates PATH idempotently. `scripts/test-install.ps1` performs the entire
workflow in a temporary path with spaces using `-NoPath` and a process-local
`$env:Path`, restoring PATH in `finally`; it never modifies the real system
PATH.

**Reason:** Distribution must work from arbitrary working directories and paths
with spaces without surprising system changes. Explicit permission reporting
and isolated testing keep ordinary tests safe while still verifying real PATH
invocation behavior.

## D-048: Acceptance coverage uses committed examples plus generated space/install scenarios

**Decision:** `examples/` holds 11 real projects (`minimal`, `multi-file`,
`library-linking`, `debug`, `release`, `custom-compiler-options`,
`custom-output`, `invalid-source`, `invalid-manifest`, `missing-library`,
`incremental`). `scripts/acceptance.ps1` copies them to a temporary directory
before building (never polluting the repository), generates the path-with-spaces
and installed-PATH scenarios, and asserts real stdout/artifacts/diagnostics
across 13 scenarios and 59 checks. The incremental benchmark fixture declares
`debug` and `release` profiles and measures ten scenarios covering default,
Debug, and Release initial/unchanged builds, changes, and clean rebuilds.

**Reason:** Committed examples make behavior inspectable and reusable, while
temporary copies and generated scenarios cover environment-dependent failures
without leaving build state in the repository. Real compiler and executable
checks validate behavior rather than exit codes alone.
