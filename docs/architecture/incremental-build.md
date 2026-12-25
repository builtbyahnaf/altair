# Incremental Builds, Fingerprinting, and Persistent State

This document describes Phase 6: deterministic content-based task
fingerprinting (`src/build/fingerprint.nrqba`), persistent versioned build state
(`src/build/build_state.nrqba`), and incremental execution
(`executor.execute_plan_incremental`), plus the CLI reporting and `--clean`
option that expose them.

The guiding rule is that a prior success is never trusted by itself. A task is
reused only when its current fingerprint matches a prior successful record,
every output expected by that record still exists with the recorded size and
SHA-256 content hash, and the state file is associated with the same project,
root, target, and profile. Anything else rebuilds.

## Scope and non-goals

In scope:

- Per-task SHA-256 fingerprints over canonical, versioned field streams.
- Project-local persistent state in `.altair/build-state.txt`.
- Up-to-date reuse, verification, invalidation, and safe recovery.
- CLI `build --clean`, rebuild reasons, and an incremental summary line.
- `clean` removing state files while preserving unrelated data.

Explicitly out of scope for this phase:

- Remote or shared caches, cross-machine cache keys, dependency downloading or
  resolution, parallel execution, and scripting.
- Compiler-provided dependency/import information. `nirqoba` is a whole-program
  compiler and emits no dep-info or machine-readable import list, so Altair
  hashes every discovered source file plus manifest/plan/compiler context. It
  does not claim language-level import tracking; changing any discovered source
  invalidates the Nirqoba compile step.
- File locking and a dedicated OS atomic-write API (not provided by Nirqoba
  1.1-stable); state replacement uses a temporary sibling file plus
  `fs.rename`, recorded in `docs/TODO.md`.

## Fingerprinting (`src/build/fingerprint.nrqba`)

Fingerprints are SHA-256 hex digests computed over a canonical length-prefixed
field stream. The stream begins with a version marker
`altair-task-fingerprint-v2` (Phase 7 bumped it from v1 to include module paths
and libraries) and groups fields under domains so different purposes can never
accidentally collide:

| Domain | Used for | Inputs |
|---|---|---|
| `task-discovery-v1` | `discovery:sources` | sorted discovered source path list and common plan/manifest/compiler context |
| `task-compile-v1` | `compile:nirqoba` | source paths and content identities, compiler arguments/options, `compiler.module_paths`, `linker.libraries`, profile, target, manifest identity, host target, compiler program/version, relevant environment, upstream IDs and fingerprints |
| `task-link-v1` | `link` | artifact/output path (including `output.filename`), plan and manifest context, upstream fingerprints |
| `task-aggregate-v1` | aggregate `target:<name>` | target identity, plan and manifest context, upstream fingerprints |
| `discovery-output-v1` | discovery output identity | the sorted source list |

Key properties:

- **Content-based.** Source inputs are hashed by reading file content
  (`file_content_identity` returns `sha256:<hex>`, `missing`, or
  `unreadable:<code>`), never by timestamp or size alone. Output verification
  likewise compares size and SHA-256 (`file_sha256`).
- **Deterministic.** Source paths are sorted, fields have a fixed order, and
  every field is length-prefixed so boundaries are unambiguous. Absent values
  are written as an explicit absent marker, distinguishing missing from empty.
- **Canonical serialization.** `list_identity` encodes a list with a count and
  per-item lengths so `["a", "bc"]` and `["ab", "c"]` cannot collide.
- **Domain separated.** Each task kind uses its own domain string and field
  pattern; domain names are included in the hashed stream.
- **No time or randomness.** No timestamps, random identifiers, or
  machine-local values are included beyond the explicit host target and
  compiler identity fields.

The discovery task deliberately fingerprints only the sorted source list and
common plan/context. A content-only edit keeps discovery up-to-date while
compile and downstream tasks rebuild because their fingerprints include source
content. Adding/removing/renaming sources changes the discovery fingerprint.
Manifest edits change `manifest_identity` in the common context, so every task
including synthetic branch targets is invalidated.

## Build state (`src/build/build_state.nrqba`)

State lives at `<project_root>/.altair/build-state.txt`, one file per project
root. It is a line-oriented text format chosen to avoid floating-point
precision issues in JSON stores and to allow strict validation:

```text
altair-build-state 1
project <escaped project name>
root <escaped project root>
target <escaped target>
profile <escaped profile>
records <n>
record 0
task <escaped task id>
fingerprint <sha256 hex>
status <success|failed|skipped|incomplete>
output <escaped output path>
output_hash <sha256 hex or empty>
output_size <integer>
message <escaped message>
end
...
```

- Escaping covers `\\`, `\n`, `\r`, and `\t`; fields are split on the first
  space and unescaped before use.
- Statuses are `RECORD_SUCCESS`, `RECORD_FAILED`, `RECORD_SKIPPED`, and
  `RECORD_INCOMPLETE` (parsed from `success`/`failed`/`skipped`/`incomplete`).
- `load_state` validates the version header, association header (`project`,
  `root`, `target`, `profile`), record count, field presence/order, hex digest
  spelling, duplicate task IDs, and record terminators before returning
  `usable = true`. It distinguishes `existed`, `malformed`, `outdated`, and
  `mismatched` states, returning an error code for unreadable files. Outdated
  version headers are rejected before other structural checks.
- `save_state` checks that the state directory/file/temp paths are strictly
  inside the project root, creates `.altair`, writes `build-state.txt.tmp`,
  and replaces `build-state.txt` with `fs.rename`. A failed write/rename
  cleans up the temp file and reports failure; the caller marks the build as
  failed with `EXEC010` if state cannot be saved.
- `clean_state` removes only `build-state.txt` and its temp sibling, then
  removes `.altair` only if it is now empty. Unrelated files in `.altair` and
  elsewhere are preserved.

### Recovery rules

| Situation | Behavior |
|---|---|
| Missing state file | Full rebuild; new state written. |
| Malformed state | Treated as unusable; tasks rebuild with reason `build state is malformed`; state replaced on success. |
| Outdated state version | Treated as unusable; tasks rebuild with an outdated-state reason; state replaced. |
| Association mismatch (project/root/target/profile) | Treated as unusable; rebuild; state replaced. |
| Unreadable state | Treated as unusable with error code; rebuild path. |
| Leftover `.tmp` from interrupted write | Ignored by load; overwritten/removed by next save or clean. |
| Interrupted build | Any state still describing the previous successful run is verified against outputs before reuse; partial or missing outputs force a rebuild. |
| Failed compile after success | Prior artifact is removed, the task record is written as failed/incomplete, and a later run rebuilds because a failed prior record is never reusable. Valid outputs are never overwritten with a false success record. |
| Missing or corrupted artifact | Size/SHA-256 mismatch forces compile with reason `output artifact is missing or invalid` or `output artifact content changed`. |
| Orphan task record (task no longer in plan) | Dropped when state is next rewritten. |

## Incremental executor (`src/build/executor.nrqba`)

`execute_plan` keeps the Phase 5 non-incremental behavior. The incremental
entry point is:

```text
execute_plan_incremental(plan, options) -> ExecutionResult
IncrementalOptions { clean_build }
incremental_options(clean_build) / default_incremental_options()
```

In plan order, for each task:

1. Compute the task's fingerprint from the current plan, project model,
   manifest identity, compiler probe, source content, and already-resolved
   upstream fingerprints (or the current upstream state for skipped
   dependents).
2. If the task is not preflight-blocked and its dependency chain succeeded,
   look up the prior record by task ID.
3. A task is `STATE_UP_TO_DATE` only if a usable prior record has status
   `success`, the same fingerprint, and every recorded output still verifies
   by size and SHA-256 and remains safely inside the allowed output layout.
4. Otherwise rebuild. Reasons are recorded per task: `clean build requested`,
   `no prior build state for task`, `build state is malformed`,
   `build state is outdated`, `build state is associated with another
   project/target/profile`, `fingerprint changed`,
   `prior build failed or was incomplete`,
   `output artifact is missing or invalid`, or `output artifact content changed`.
5. A stale artifact is removed before compilation on every failure branch, so
   a failed compile can never leave an older executable runnable by
   `altair run`. Failed or skipped tasks are recorded without claiming success;
   dependents of failed tasks are skipped.
6. A record is written only after the task succeeds and its output is verified.
7. State is saved atomically (temp + rename) when it changed or was unusable;
   if saving fails the execution result fails with `EXEC010`
   (`execution_diagnostics.CODE_STATE_SAVE`).

`ExecutionResult` carries `up_to_date_count`, `compiler_launches`,
`state_saved`, and per-task `task_reasons`, while retaining the Phase 5
success/failed/skipped counts and artifact verification fields.

## CLI behavior

- `altair build` runs `execute_plan_incremental` with `default_incremental_options()`.
- `altair build --clean` runs it with `clean_build = true`, so every task
  rebuilds with reason `clean build requested` while still writing fresh state.
- Task lines keep the form `task <id>: <state>` (`up-to-date`, `succeeded`,
  `failed`, `skipped`), optionally followed by ` - <message>` and
  ` (rebuild reason: <reason>)` when a rebuild reason exists.
- `build` prints
  `incremental summary: executed <X>, up-to-date <Y>, skipped <Z>, compiler launches <N>`
  before `build succeeded` / `build failed`. `executed` counts succeeded plus
  failed tasks, excluding up-to-date and skipped tasks.
- `run` uses the same incremental executor but does not print the summary; it
  executes the verified artifact as before.
- `--clean` is accepted only by `build`; `run --clean` and `clean --clean`
  report `CLI004` and exit 2.
- `build --dry-run` is unchanged and performs no state or output work.
- `clean` removes the configured output directory, then removes build state
  (`removed build state` when state files were present). It preserves sources
  and unrelated files, including unrelated files inside `.altair`; a clean
  with nothing to remove still prints `nothing to clean`.

## Verified test coverage

- `tests/fingerprint_test.nrqba`: canonical serialization, field-boundary and
  list-boundary collision resistance, missing-vs-empty distinction, domain
  separation, file content identities, and hex validation.
- `tests/build_state_test.nrqba`: round-trip save/load, escaping, version/
  malformed/association-mismatch recovery, duplicate task rejection, atomic
  replacement via temp file, orphan/record handling, and clean-state safety.
- `tests/incremental_test.nrqba`: a real multi-module Nirqoba project compiled
  through the actual compiler across scenarios A–Q (first build, unchanged
  rebuild, single and multi-file changes, rename, deletion, failed compile
  after success, recovery after failure, missing/corrupted artifact,
  malformed/outdated/missing state, profile and manifest option changes,
  project/target rename, clean preservation, `clean_build`, and reuse after
  clean), verifying both state transitions and produced program behavior.
- `scripts/smoke.ps1`: 42 executable-level checks including first build summary
  and state file creation, unchanged rebuild with zero compiler launches,
  changed-source rebuild reason, `build --clean`, missing artifact rebuild,
  malformed state replacement, `--clean` rejection on `run`/`clean`, clean
  preservation of sources/unrelated data, Phase 7 command/help/version
  behavior (`0.1.39-rc`), `init`/`new` scaffolding and diagnostics, and
  `plan`/profile behavior.
- `scripts/acceptance.ps1`: 13 scenarios / 59 checks against the real projects
  under `examples/`, including Debug/Release runs, a failed compile removing a
  stale artifact so `altair run` refuses to execute it, incremental unchanged
  and changed rebuilds, invalid manifest/library diagnostics, paths with
  spaces, and an installed PATH-resolved executable run in Debug and Release.
- `scripts/test-install.ps1`: 16 checks covering isolated install/verify/PATH
  resolution/uninstall without modifying the real PATH.
- `scripts/benchmark.ps1`: ten real scenarios on a multi-module fixture with
  declared `debug` and `release` profiles.

## Benchmark results

Recorded from `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\benchmark.ps1`
on the development machine (Windows x64, single run, wall-clock per Altair
invocation; intended for regression comparison, not statistical claims):

| Scenario | Elapsed (ms) | Executed | Up-to-date | Skipped | Compiler launches | Output correct |
|---|---:|---:|---:|---:|---:|---|
| initial build | 339.4 | 4 | 0 | 0 | 1 | yes |
| unchanged rebuild | 78.5 | 0 | 4 | 0 | 0 | yes |
| initial Debug build | 315.2 | 4 | 0 | 0 | 1 | yes |
| unchanged Debug rebuild | 64.0 | 0 | 4 | 0 | 0 | yes |
| initial Release build | 218.1 | 4 | 0 | 0 | 1 | yes |
| unchanged Release rebuild | 68.6 | 0 | 4 | 0 | 0 | yes |
| single-file change (Release) | 292.7 | 3 | 1 | 0 | 1 | yes |
| multi-dependent change (Release) | 308.2 | 3 | 1 | 0 | 1 | yes |
| clean rebuild (`build --clean --profile release`) | 386.1 | 4 | 0 | 0 | 1 | yes |
| clean then build (Release) | 356.5 | 4 | 0 | 0 | 1 | yes |

The unchanged rebuild performs no compiler launch: it computes fingerprints
(which reads current source content, since the compiler provides no dep-info),
loads and validates build state, verifies artifact size and SHA-256, and keeps
state unchanged. Phase 7 adds no caching shortcuts; switching profiles or
changing module paths/libraries changes fingerprints and therefore rebuilds.
No speculative optimization was added beyond avoiding compiler launches and
unnecessary state writes.
