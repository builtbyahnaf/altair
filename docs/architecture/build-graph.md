# Build Model, Graph, and Planner

This document describes the build-planning layer under `src/build/`. It
converts a validated project model into an inspectable, deterministic build
plan. Planning itself constructs and inspects plans only: no task executes, no
process is spawned, and no artifact is produced while planning or rendering a
plan. `BuildPlan.plan_only` records that plans are pure data. Phase 5 added the
sequential executor (`executor.nrqba`); the build model now marks tasks with a
verified execution path (Nirqoba discovery, compilation, linking, and aggregate
target) as `execution_supported = true`, while unsupported tasks stay
planned-only and fail executor preflight.

## Module map

| Module | Responsibility |
|---|---|
| `task` | `TaskKind`, `TaskSpec`, and `TaskTable` (flat parallel-column task storage) with constructors, copy, and reconstruction helpers. |
| `artifact` | Pure artifact naming and path resolution from output kind, project name, platform, configuration, and explicit `output.filename`. |
| `build_model` | `BuildModel`: copies project configuration into planner-owned values (including module paths and libraries), applies a named build profile, and generates the initial task table from the project model. |
| `graph` | `BuildGraph`: directed dependency graph over tasks, edge and structural validation, cycle detection, and deterministic topological ordering. |
| `graph_diagnostics` | Stable `GRAPH001`-`GRAPH007` diagnostic codes and located diagnostic construction. |
| `plan` | `BuildPlan`, `PlanTask`, `PlanOptions`, and `PlanResult`; reconstruction of ordered plan tasks and `describe_order`. |
| `planner` | `plan_project`: validates planning input, target/profile options (including built-in `debug`/`release` profiles), output-kind and host compatibility, builds tasks, graph, topological order, and the final inspectable plan. |
| `plan_diagnostics` | Stable `PLAN001`-`PLAN005` diagnostic codes and planning diagnostic construction. |
| `plan_render` | Pure plain-text rendering of a `BuildPlan` for inspection. |

## Task model and construction/execution split

`TaskKind` is a flat, extensible vocabulary: source discovery, compilation,
link, asset processing, dependency preparation, and aggregate target. New kinds
can be added without changing graph storage or traversal.

A `TaskSpec` carries a stable task ID, label, kind, optional language/origin,
one free-form `input` (used for dependency requirements), one `output`,
input/exclude/dependency lists, an optional manifest location, and
`execution_supported`. Task constructors default to
`execution_supported = false`; the build model marks tasks whose execution path
exists in the current phase as executable. Unsupported tasks remain
planned-only and are rejected by executor preflight with `EXEC001`.

Task generation in `build_model` creates:

- `discovery:sources` and `compile:nirqoba` for Nirqoba sources;
- `discovery:external:<lang>` and `compile:external:<lang>` for configured
  external C/C++ languages;
- `dependency:<name>` preparation tasks carrying the requirement as `input`;
- `assets` when asset patterns exist;
- `link` producing the configured artifact path;
- `target:<project>` aggregating `link` and `assets`.

Dependencies are explicit directed edges represented by dependency IDs.

## Graph representation and validation

`BuildGraph` stores tasks in a `TaskTable` and adjacency as flat columns
(`prerequisite_items/start/len` and `dependent_items/start/len`). Occupied rows
stay contiguous and sorted by task ID, so node lookup is deterministic and
ordering does not depend on insertion order. Adding an edge records the
prerequisite on the dependent's prerequisite column and the dependent on the
prerequisite's dependent column.

`validate_structure` and `validate` detect and report:

| Code | Meaning |
|---|---|
| `GRAPH001` | Duplicate task ID. |
| `GRAPH002` | Edge references a missing dependency ID. |
| `GRAPH003` | Duplicate edge. |
| `GRAPH004` | Self-dependency. |
| `GRAPH005` | Dependency cycle (message shows the cycle path). |
| `GRAPH006` | Invalid task node (for example empty ID). |
| `GRAPH007` | Invalid edge/node index. |

Graph diagnostics use the task's manifest location when available. Graph and
planning failures map to exit code 1 through `diagnostic.exit_code_of`.

## Deterministic planning

`plan_project(analysis, options)` performs:

1. Input validation: an invalid semantic analysis reports `PLAN001` at the
   project location.
2. Target resolution: an empty target defaults to the project target; any other
   value must match the declared project target or report `PLAN003` at the
   name declaration.
3. Output and host compatibility (Phase 7): a non-executable `output.kind`
   reports `PLAN004` (the Nirqoba 1.1 backend builds whole-program executables
   only), and `output.platforms`/`output.architectures` lists that do not
   contain the running host token (`windows`, `x64`) report `PLAN005`.
4. Profile resolution: an empty profile applies nothing; a declared profile is
   applied; `debug` and `release` fall back to built-in definitions only when
   not declared; any other profile reports `PLAN002` at the project block with
   a hint listing declared profiles plus any undeclared built-in ones.
5. Build model and task generation, including profile option merging after
   global compiler/linker options; module paths and library arguments come from
   the model.
6. Graph construction and validation, then Kahn topological ordering using a
   min-heap keyed by task ID. Ties are therefore resolved deterministically by
   task ID.
7. Construction of an ordered `BuildPlan` whose tasks are numbered from one.

Planning is repeatable: equivalent inputs produce the same order, artifact
path, and metadata. Plan task data is stored in a `TaskTable`; `PlanTask` values
are reconstructed on demand through `plan_task_at` (one-based `order` equals
index + 1).

## Inspection and rendering

`plan_render.render_plan` renders a plan as deterministic plain text. The header
states `altair plan - inspection only; no build tasks are executed`; each task
has its order, ID, kind, label, optional fields, manifest location, and
`execution: executable` or `execution: planned only`; the footer states that no
tasks ran and no artifacts were produced. Rendering is separate from the plan
data model and performs no filesystem, process, or compiler work. The CLI uses
this renderer for `altair build --dry-run`.

## Verified planning baseline

Focused planner tests assert the complete order for
`tests/fixtures/altair/semantic-valid.altair` with default options:

```text
assets -> dependency:helper_lib -> dependency:nirqoba-core -> discovery:external:C -> compile:external:C -> discovery:external:Cpp -> compile:external:Cpp -> discovery:sources -> compile:nirqoba -> link -> target:semantic-fixture
```

The same fixture with the `release` profile renders `profile: release` and the
release artifact path `fixture-root/dist/semantic-fixture.exe`. The minimal
fixture plans exactly two tasks (`link`, then `target:minimal`) with no profile
and artifact `fixture-root/build/minimal.exe`. Focused graph tests also pin the
exact `GRAPH001`-`GRAPH007` messages, fix hints, locations, and cycle paths, so
diagnostic wording changes are intentional.

## Flat-column storage and Nirqoba limitation

Nirqoba's semantic-analyzer import graph currently hits the generic instantiation
limit (`NRQ3041`, see `docs/TODO.md` §5.7) when additional `List<NewStruct>`
types are introduced alongside the analyzer. Phase 4 therefore stores tasks and
graph adjacency in flat columns built only from already-instantiated element
types (`string_owned`, `int`, `bool`, `Diagnostic`). The public API still
exposes value types (`TaskSpec`, `TaskKind`, `PlanTask`) reconstructed from the
columns; this keeps the architecture replaceable once the compiler defect is
fixed without changing planner behavior.

## Phase 5 execution integration

Phase 5 left this planning layer intact and added the sequential executor,
output safety checks, cleaner, and Nirqoba compiler backend under `src/build/`
and `src/toolchain/`. The CLI now drives planning and execution through
`build`, `run`, and `clean`; `build --dry-run` renders a plan through
`plan_render` and executes nothing. See
[`cli.md`](cli.md) for the command behavior, exit codes, and execution
guarantees. Plans still carry `plan_only = true` to mean that plan data itself
is never execution; per-task `execution_supported` decides what the executor
may run.

## Phase 7 planning integration

Phase 7 keeps planning pure while extending it for production configuration:

- Built-in `debug` (optimization `none`, `debug_info = true`) and `release`
  (optimization `speed`, `debug_info = false`, compiler option
  `--ipo=aggressive`) profiles are used only when a matching declared profile
  does not exist. `profile_hint` always lists available profiles including
  undeclared built-ins.
- `PLAN004` rejects `static-library` and `shared-library` output kinds before
  any task is generated. `PLAN005` rejects output platform/architecture lists
  that lack the running host (`windows`/`x64` on the verified platform),
  because Altair builds only for the running host.
- Planning input still produces the same deterministic plan; the backend later
  forwards module paths, libraries, and linker options, and all of them (plus
  the selected profile) participate in task fingerprints (v2).

## Phase 6 incremental integration

Phase 6 adds `fingerprint.nrqba`, `build_state.nrqba`, and
`executor.execute_plan_incremental` without changing planning output. Task IDs,
kinds, inputs/excludes, output paths, and upstream dependency IDs from the plan
feed each task fingerprint, and upstream fingerprints propagate along the DAG.
Plan-level fields (target, profile, compiler/linker options, output layout,
platforms, architectures, manifest identity) are part of every fingerprint,
so manifest or option edits invalidate the whole plan while unchanged
independent branches remain reusable. Discovery fingerprints cover the sorted
source path list; compile fingerprints cover source content identities,
compiler arguments, and context. The executor skips a task only when a prior
successful record matches the current fingerprint and its outputs verify.
`build --clean` bypasses reuse. Details, state format, recovery rules, and
benchmarks are in [`incremental-build.md`](incremental-build.md).
