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
`altair-task-fingerprint-v1` and groups fields under domains so different
purposes can never accidentally collide:

| Domain | Used for | Inputs |
|---|---|---|
| `task-discovery-v1` | `discovery:sources` | sorted discovered source path list and common plan/manifest/compiler context |
| `task-compile-v1` | `compile:nirqoba` | source paths and content identities, compiler arguments/options, profile, target, manifest identity, host target, compiler program/version, relevant environment, upstream IDs and fingerprints |
| `task-link-v1` | `link` | artifact/output path, plan and manifest context, upstream fingerprints |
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

