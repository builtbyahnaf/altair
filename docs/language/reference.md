# Altair Language Reference

This is a practical guide to writing `.altair` files. The formal rules and
exact recovery behavior live in
[`specification.md`](specification.md).

## A complete manifest example

```altair
// build.altair
project {
  name = "hello-altair"
  package = "com.example.hello-altair"
  version = "0.1.0-beta"
  description = "A small project exercising every semantic block."
  author {
    name = "Example Author"
    email = "author@example.com"
  }
  sources {
    include = ["src/**/*.nrqba"]
    exclude = ["src/generated/**"]
  }
  assets {
    include = ["assets/**/*"]
  }
  external {
    C {
      sources = ["native/**/*.c"]
      include = ["native/include"]
    }
    Cpp {
      sources = ["native/**/*.cpp"]
    }
  }
  dependencies {
    nirqoba-core = "1.0"
    helper_lib = "^2.1.0"
  }
  profiles {
    debug {
      optimization = none
      debug_info = true
      compiler_options = ["-O0", "--debug"]
    }
    release {
      optimization = speed
      debug_info = false
      compiler_options = ["-O2"]
      linker_options = ["--verbose"]
    }
  }
  output {
    kind = executable
    directory = "dist"
    filename = "hello-altair.exe"
    platforms = [windows, linux]
    architectures = [x64, arm64]
  }
  compiler {
    options = ["-O2", "--fast-math"]
    module_paths = ["src", "vendor/nirqoba"]
  }
  linker {
    libraries = ["user32"]
    options = []
  }
}
```

Declarations are separated by newlines. Semicolons are allowed but optional;
the example uses newlines only.

## Declarations

There are three declaration forms:

| Form | Purpose | Example |
|---|---|---|
| Project | Top-level project block | `project { ... }` |
| Block | Named nested grouping | `dependencies { ... }` |
| Property | Named value | `name = "altair"` |

Property names and block names are identifiers: they start with a letter or
underscore, continue with letters, digits, underscores, or hyphens, and are
case-sensitive. `dependencies`, `nirqoba-core`, and `_internal` are valid
names. `project`, `true`, and `false` are keywords and cannot be names.

Blocks may contain properties, other blocks, and (syntactically) nested
`project` declarations. A nested `project` is a syntax error (`PARSE009`);
direct semantic analysis of an already-parsed AST also rejects it as `SEM013`.
Keep `project` at the top level. Properties hold a value and cannot contain
child declarations.

## Values

| Value | Examples | Notes |
|---|---|---|
| String | `"hello"`, `"line\nbreak"`, `""` | Double-quoted, single line |
| Integer | `42`, `-4`, `1_000` | Signed 64-bit; underscores between digits |
| Float | `2.5`, `2.5e1`, `-1.5e-3`, `1_0.2_5` | Decimal, optional exponent |
| Boolean | `true`, `false` | Case-sensitive keywords |
| Identifier | `release`, `x86_64-pc-windows-msvc` | Bare name, not quoted |
| Array | `["core", "fixture"]`, `[1, 2]`, `[]` | Any values; newlines and trailing comma allowed |

String escapes: `\"`, `\\`, `\n`, `\r`, `\t`. Other backslash sequences report
`LEX003`. A string cannot span lines; a raw newline before the closing quote
reports `LEX002`.

Number rules:

- Underscores may appear only singly between digits: `1_000` is valid;
  `1_` and `1__0` are malformed. A leading underscore like `_1` starts an
  identifier, not a number.
- A fraction needs digits after `.`: `1.` reports `LEX004`.
- An exponent needs digits after `e`/`E`: `1e` reports `LEX004`.
- Digits followed by letters, such as `12abc`, report `LEX004`.
- A leading `-` is part of the number only when a digit follows immediately.

## Comments and whitespace

```altair
// Line comment to the end of the line.
/* Block comment, which can /* nest */ and span
   multiple lines. */
```

Spaces, tabs, and carriage returns are ignored. Newlines separate
declarations. Inside arrays, newlines are ignored around items and commas.

## Arrays

Arrays may be empty or contain any mix of values, including other arrays:

```altair
empty = []
tags = ["core", "fixture"]
matrix = [
  [1, 2],
  [true, false],
]
```

Items are separated by commas. A trailing comma before `]` is allowed.
Semicolons are not valid inside arrays. Newlines may appear before items, after
commas, and before `]`. Semantic validation decides which array element types
and lengths each manifest field accepts.

## Manifest schema

A manifest must contain exactly one top-level `project { ... }` block and no
other top-level declarations.

### Project properties and blocks

| Member | Form | Required | Notes |
|---|---|---|---|
| `name` | property | yes | Lowercase project identifier: starts with a letter, then lowercase letters, digits, `-`, or `_`; at most 64 characters |
| `package` | property | no | Dot-separated project identifiers, at most 128 characters; defaults to `name` |
| `version` | property | yes | `major.minor` or `major.minor.patch`, optional `-label` (`1.0.0`, `0.1.0-beta`) |
| `description` | property | no | Any string, including empty |
| `author` | block | no | Author metadata |
| `sources` | block | no | Source path patterns |
| `assets` | block | no | Asset path patterns |
| `external` | block | no | External C/C++ source configuration |
| `dependencies` | block | no | Dependency requirements |
| `profiles` | block | no | Named build profiles |
| `output` | block | no | Output kind, directory, and target choices |
| `compiler` | block | no | Global compiler options |
| `linker` | block | no | Global linker options |

Each block may appear at most once in `project`. Known names used with the
wrong declaration form report `SEM013`; unknown names report `SEM004` or
`SEM005`.

### Author

```altair
author {
  name = "Example Author"
  email = "author@example.com"
}
```

`name` is required and must be a non-empty string. `email` is optional and must
look like `local@domain`: exactly one `@`, non-empty parts, and no whitespace.

### Sources and assets

```altair
sources {
  include = ["src/**/*.nrqba"]
  exclude = ["src/generated/**"]
}
```

`include` is required and must contain at least one non-empty path pattern.
`exclude` is optional; its array may be empty. Both accept `*` and `?`
wildcards.

### Compiler and linker options

```altair
compiler {
  options = ["-O2", "--fast-math"]
  module_paths = ["src", "vendor/nirqoba"]
}
linker {
  libraries = ["user32", "native/helper.lib"]
  options = []
}
```

`compiler` accepts:

- `options` (required): array of non-empty strings; may be empty. Only
  verified self-contained Nirqoba 1.1 flags are accepted — `-O0`, `-O1`,
  `-O2`, `-O3`, `-Os`, `-Oz`, `--fast-math`, `--inspect-cdmm`, `--debug`,
  `--debug-enabled`, `--pgo-generate`, `--native`, `--verbose`,
  `--no-warnings`, `--remarks`, and the `=` families `--opt-level=0|1|2|3|s|z`,
  `--ipo=standard|aggressive|minimal`,
  `--pgo-cold=default|optsize|minsize|optnone`,
  `--target-profile=portable|native|explicit`,
  `--warning-level=low|medium|high`,
  `--warning-confirm=auto|always|never`, and non-empty `--pgo-use=`,
  `--pgo-sample=`, `--remarks=`, `--warnings=`. Empty entries report `SEM010`
  with a non-empty-value hint; unsupported flags, separated-value flags, and
  flags controlled by Altair (`-o`, `--out-dir`, `--emit`, `--module-path`,
  `--link-lib`, `--link-arg`) report `SEM014`.
- `module_paths` (optional): array of non-empty path strings. Relative paths
  resolve against the project root; each entry is forwarded as a repeated
  `--module-path <dir>`.

`linker` accepts:

- `options` (required): array of non-empty strings; may be empty. Each entry
  is forwarded as a separate `--link-arg <entry>`.
- `libraries` (optional): array of non-empty strings. A plain name such as
  `user32` (no whitespace/control/`<>:"|?*/`) or a path containing `/` or `\`
  (resolved against the project root) is forwarded as `--link-lib <library>`.

Both blocks may also appear under `profiles.<name>` as `compiler_options` and
`linker_options`, which append after the global options when that profile is
selected.

### Output

```altair
output {
  kind = executable
  directory = "dist"
  filename = "hello-altair.exe"
  platforms = [windows, linux]
  architectures = [x64, arm64]
}
```

All properties are optional:

| Property | Values | Default |
|---|---|---|
| `kind` | `executable`, `static-library`, `shared-library` | `executable` |
| `directory` | Non-empty literal path (no wildcards) | `<root>/build` |
| `filename` | Safe single filename (no directory separators or `<>:"|?*`, no control characters, not `.`/`..`, not starting with a space, not ending with a dot or space, not a reserved Windows device name) | `<project>-<platform>` naming |
| `platforms` | Non-empty unique array from `windows`, `linux`, `macos` | `[windows]` |
| `architectures` | Non-empty unique array from `x64`, `x86`, `arm64` | `[x64]` |

Altair `0.1.39-rc` builds only whole-program executables for the running host:
the planner rejects non-executable `kind` with `PLAN004` and output
platform/architecture lists without the host token (`windows`/`x64`) with
`PLAN005`.

### Profiles

```altair
profiles {
  debug {
    optimization = none
    debug_info = true
    compiler_options = ["-O0", "--debug"]
    linker_options = []
  }
  release {
    optimization = speed
    debug_info = false
    compiler_options = ["--ipo=aggressive"]
  }
}
```

Each child must be a profile block. Profile names follow project-name rules and
must be unique. All profile properties are optional:

| Property | Values | Effect |
|---|---|---|
| `optimization` | `none`, `speed`, or `size` | Applied as the optimization setting when selected |
| `debug_info` | Boolean `true` or `false` | Adds `--debug` when `true` |
| `compiler_options` | Array of non-empty strings; may be empty | Validated with the same self-contained flag rules as `compiler.options` |
| `linker_options` | Array of non-empty strings; may be empty | Forwarded as `--link-arg <entry>` |

Built-in profiles exist for `debug` and `release` and are used only when the
manifest does not declare a profile with that name:

| Profile | Optimization | `debug_info` | Extra compiler options |
|---|---|---|---|
| `debug` | `none` | `true` | none |
| `release` | `speed` | `false` | `--ipo=aggressive` |

An undeclared profile name reports `PLAN002`; the hint lists declared profiles
plus undeclared built-in ones. Omitting `--profile` applies no profile.

### Dependencies

```altair
dependencies {
  nirqoba-core = "1.0"
  helper_lib = "^2.1.0"
}
```

Each child is a property whose name is a dependency identifier (package-name
rules: dot-separated project identifiers) and whose value is a non-empty string
requirement. Dependency names must be unique. An empty `dependencies { }` block
is valid.

### External languages

```altair
external {
  C {
    sources = ["native/**/*.c"]
    include = ["native/include"]
  }
  Cpp {
    sources = ["native/**/*.cpp"]
  }
}
```

Only `C` and `Cpp` child blocks are accepted, each at most once. `sources` is
required: a non-empty array of non-empty path patterns (`*` and `?` accepted).
`include` is optional: an array of non-empty literal paths (wildcards
rejected); it may be empty. These blocks configure external sources only; no
C/C++ compilation is performed yet.

## Manifest paths

Paths in the manifest are interpreted against the directory containing
`build.altair`, never the process working directory:

- Relative paths are normalized and joined to the project root. They cannot
  escape the root (`../outside` reports `SEM012`).
- Absolute drive paths (`C:/Source/...`) and complete UNC paths
  (`\\server\share\...`) are accepted and keep their own root.
- Root-relative paths (`/foo`, `\foo`) and drive-relative paths (`C:foo`) are
  rejected.
- Wildcards `*` and `?` are accepted only in pattern fields (`sources.include`,
  `sources.exclude`, `assets.include`, `assets.exclude`, `external.C/Cpp.sources`).
- Paths in `output.directory` and `external.C/Cpp.include` are literal paths and
  must not contain wildcards.
- Spaces are preserved, and `/` and `\` separators may be mixed. Redundant
  separators and `.`/`..` segments are normalized, so equivalent spellings
  produce identical `value` strings while `raw` keeps the manifest spelling.
- Validation is lexical only. The analyzer does not check whether a path exists
  on disk. The resulting `ProjectModel` retains one-based declaration
  `SourceLocation` values for identity properties and model components; defaults
  and absent values have `present = false`.

## Canonical form

The AST renderer produces a stable canonical form used by tests:

- two-space indentation;
- one declaration per line, newline-separated;
- blocks always multi-line, even when empty;
- arrays on a single line, with `, ` between items and no trailing comma;
- strings escaped with `\"`, `\\`, `\n`, `\r`, `\t`;
- a property with no parsed value renders as `name = <missing>`.

Comments and original spacing are not preserved by rendering.

## Diagnostics at a glance

Lexical diagnostics:

| Code | Meaning | Typical fix |
|---|---|---|
| `LEX001` | Invalid character | Remove or replace the byte; a lone `/` is not an operator |
| `LEX002` | Unterminated string | Close the string on the same line |
| `LEX003` | Invalid escape | Use `\"`, `\\`, `\n`, `\r`, or `\t` |
| `LEX004` | Invalid number | Fix underscores, fraction/exponent digits, or range |
| `LEX005` | Unterminated block comment | Close with `*/` |

Syntax diagnostics:

| Code | Meaning | Typical fix |
|---|---|---|
| `PARSE001` | Unexpected token | Add the missing token or remove the extra one |
| `PARSE002` | Unexpected end of file | Complete the declaration, value, or block |
| `PARSE003` | Expected identifier | Reserved; not currently emitted |
| `PARSE004` | Expected declaration | Start the line with `name =` or `name {` |
| `PARSE005` | Expected value | Put a value after `=` |
| `PARSE006` | Unclosed array | Add `]` |
| `PARSE007` | Unclosed block | Add `}` for the reported `{` |
| `PARSE008` | Nesting too deep | Reduce block/array nesting below the limit (default 64) |
| `PARSE009` | Nested `project` | Move `project` to the top level |

Semantic diagnostics (only reported after a clean parse):

| Code | Meaning | Typical fix |
|---|---|---|
| `SEM001` | Missing `project` block | Add one top-level `project { ... }` |
| `SEM002` | Multiple `project` blocks | Keep exactly one |
| `SEM003` | Unexpected top-level declaration | Move it inside `project` or remove it |
| `SEM004` | Unknown property | Check the spelling and allowed properties for this block |
| `SEM005` | Unknown block | Check the block name and its placement |
| `SEM006` | Duplicate property | Keep one declaration; the hint names the first |
| `SEM007` | Duplicate block | Keep one block; the hint names the first |
| `SEM008` | Missing required property | Add the required property to the reported block |
| `SEM009` | Wrong value/array-item type | Use the quoted string, boolean, identifier, or array shown in the hint |
| `SEM010` | Invalid value | Fix empty values, unsupported choices, duplicates, version, or email format |
| `SEM011` | Invalid identifier | Use valid project, package, dependency, or profile names |
| `SEM012` | Invalid path or pattern | Use a manifest-relative path that stays inside the root and respects wildcard rules |
| `SEM013` | Wrong declaration kind or nested `project` | Use `name = ...` for properties and `name { ... }` for blocks |
| `SEM014` | Unsupported compiler option | Use a verified self-contained Nirqoba flag or a dedicated `module_paths`/`libraries`/`output` setting |

## Scripting is not supported

`build.altair` is strictly declarative: there are no expressions, conditionals,
loops, procedures, imports, or shell commands. Use declared profiles, output
settings, and compiler/linker options to describe each configuration; see
[scripting and the configuration model](scripting.md) for the blocker and the
supported model.

## Using the frontend from Nirqoba

```nirqoba
import "../src/language/frontend";

let Result<FrontendResult, int> loaded = parse_file("build.altair");
match (loaded) {
    Result.Err(code) => {
        // Filesystem failure; see fs.error_message(code).
    }
    Result.Ok(parsed) => {
        // parsed.document is an AstDocument.
        // parsed.diagnostics is sorted by line and column.
    }
}
```

For in-memory text use `parse_source(file, source)` or
`parse_source_with_max_depth(file, source, max_depth)`. The frontend runs the
lexer and parser only; it does not perform semantic checks or execute project
behavior.

## Using semantic analysis and the loader

```nirqoba
import "../src/project/semantic";

var SemanticResult analysis = analyze_source("proj", "build.altair", source);
if (!analysis.valid) {
    // analysis.diagnostics contains located LEX*, PARSE*, or SEM* errors.
}
// analysis.project is a ProjectModel when analysis.valid is true.
```

`analyze(file, root, document)` validates an existing AST directly. If the
frontend reports lexical or syntax diagnostics, `analyze_source` skips
semantic analysis and returns those diagnostics unchanged.

To load and validate `<root>/build.altair` from disk:

```nirqoba
import "../src/project/loader";

match (load_project("proj")) {
    Result.Err(error) => {
        // error.stage is "manifest"; error.message explains the read failure.
    }
    Result.Ok(project) => {
        // project.root, project.manifest_path, and project.analysis.
    }
}
```

`loader.load_project` does not currently compute a manifest fingerprint because
of the recorded Nirqoba `NRQ3041` limitation; `manifest.load` still returns the
SHA-256 digest for callers that only need manifest text and fingerprinting.

## Using the build planner

Phase 4 planning consumes a valid `SemanticResult` and produces an inspectable
plan. Planning performs no process execution and writes no artifacts:

```nirqoba
import "../src/build/planner";
import "../src/build/plan";
import "../src/build/plan_render";

let PlanResult result = plan_project(&analysis, plan_options("", "release"));
if (!result.ok) {
    // result.diagnostics contains PLAN* or GRAPH* failures.
}
// result.plan holds the ordered task table and artifact path.
let string_owned order = describe_order(&result.plan);
let string_owned rendered = render_plan(&result.plan);
```

`plan_options(target, profile)` defaults an empty target to the project target
and an empty profile to no profile. Invalid manifests produce `PLAN001`, unknown
profiles `PLAN002` (declared profiles plus built-in `debug`/`release` are
accepted), unknown targets `PLAN003`, non-executable output kinds `PLAN004`,
and output configurations that omit the running host token `PLAN005`; graph
construction reports `GRAPH001`-`GRAPH007` for duplicate/missing/self/cyclic
dependencies. Plan tasks are numbered from one and retrieved with
`plan_task_at(&result.plan, index)`; `task_count` and `plan_task_count` report
the task total. `plan_only = true` records that plan data is not execution;
tasks with a verified backend in the current phase have `execution_supported =
true`, while unsupported tasks stay planned-only. See
[`../architecture/build-graph.md`](../architecture/build-graph.md) for the full
planning model and diagnostics.

Phase 5 adds sequential execution over a valid plan:

```nirqoba
import "../src/build/executor";

let ExecutionResult execution = execute_plan(&result.plan);
// execution.ok, per-task states/messages, diagnostics, compiler stdout/stderr,
// and artifact verification fields are read through the public accessors.
```

`execute_plan` preflights unsupported tasks and unsafe output layouts before
any side effect, removes a stale artifact before compiling, skips dependents of
failed tasks, and verifies the artifact after success. See
[`../architecture/cli.md`](../architecture/cli.md) for the execution and command
contracts.

## Inspecting the AST

```nirqoba
import "../src/language/ast";
import "../src/language/ast_render";

var AstDocument doc = parsed.document;
var int32 root = doc.first_root();
while (root != AST_NONE) {
    // declaration_kind, declaration_name, declaration_location, ...
    root = doc.declaration_next(root);
}
```

Arrays expose `array_count`, `array_first`, `array_next`, and `array_at`.
Invalid handles return safe defaults instead of failing. See
[`specification.md`](specification.md) for the complete API and location rules.

## Fixtures

The fixtures under `tests/fixtures/altair/` double as small examples.

Syntax fixtures:

- [`valid-project.altair`](../../tests/fixtures/altair/valid-project.altair)
  — grammar exercise; not a complete valid manifest
- [`invalid-syntax.altair`](../../tests/fixtures/altair/invalid-syntax.altair)
- [`recovery.altair`](../../tests/fixtures/altair/recovery.altair)

Semantic fixtures:

- [`semantic-minimal.altair`](../../tests/fixtures/altair/semantic-minimal.altair)
  - minimal valid manifest with defaults and absent optionals
- [`semantic-valid.altair`](../../tests/fixtures/altair/semantic-valid.altair)
  — complete valid manifest with every semantic block
- [`semantic-invalid.altair`](../../tests/fixtures/altair/semantic-invalid.altair)
  — syntax-valid manifest with multiple semantic errors
