# Build Scripting and Configuration Model

Altair `0.1.39-rc` does **not** support procedural build scripting. You cannot
write expressions, conditionals, loops, functions, imports, or custom task
procedures in `build.altair`. This page states the exact blocker and explains
the declarative model that is supported and verified today.

## What the DSL supports

`build.altair` is a strictly declarative document:

```text
project { block-declaration* }
block-declaration := identifier "{" declaration* "}"
declaration       := identifier "=" value
value             := string | integer | float | boolean | identifier | array
array             := "[" (value ("," value)* ","?)? "]"
```

Parsing (`LEX*`/`PARSE*`), semantic validation (`SEM*`), and planning (`PLAN*`)
are separate stages. The frontend parses and validates only this shape; it
never evaluates code or performs filesystem or process operations.

Anything else is rejected:

- No expressions or operators (`name = "a" + "b"`, arithmetic, comparisons).
- No conditionals, loops, procedures, or task declarations.
- No imports, includes, environment lookups, or template strings.
- No shell commands or script blocks.

## Why scripting is unavailable

Procedural scripting is blocked by design and by missing infrastructure, not by
an oversight:

1. **No language surface.** The `.altair` lexer/parser deliberately implements
   only the declarative grammar above. There is no expression, statement,
   function, or conditional syntax to analyze, and adding it would require a
   new language design (types, scoping, evaluation, error locations).
2. **No safe evaluator or execution sandbox.** Executing user-supplied logic
   during configuration/planning would require a verified evaluator with
   deterministic behavior, resource limits, and a security model for process
   and filesystem access. None exists in Altair or the verified Nirqoba 1.1
   standard library.
3. **Determinism and fingerprinting.** Plans must be reproducible and safe to
   fingerprint. Arbitrary scripts that read the environment or filesystem at
   plan time would complicate correctness and cache invalidation.

Altair will not fake scripting by invoking PowerShell, a shell, or an embedded
interpreter from the manifest: that would be an undocumented workaround outside
Nirqoba and would bypass the manifest's validation and safety guarantees.

## Supported configuration model

Use manifest entries and profiles for everything that differs between build
configurations. Verified settings:

| Need | Declarative setting |
|---|---|
| Optimization level | `profiles.<name>.optimization` (`none`, `speed`, `size`) and/or verified `-O*`/`--opt-level=` flags in `compiler.options` / `compiler_options` |
| Debug information | `profiles.<name>.debug_info` (adds `--debug`) and/or `--debug` / `--debug-enabled` |
| Per-configuration flags | `profiles.<name>.compiler_options` and `profiles.<name>.linker_options` |
| Cross-profile flags | `compiler.options` and `linker.options` |
| Module search directories | `compiler.module_paths` (resolved relative to the manifest, forwarded as `--module-path <dir>`) |
| Libraries | `linker.libraries` (names such as `user32` or paths, forwarded as `--link-lib <lib>`) |
| Raw linker arguments | `linker.options` (forwarded as `--link-arg <arg>` per entry) |
| Output location/name | `output.directory` and `output.filename` |
| Per-configuration output | Run the same project with different `--profile` values; each profile participates in task fingerprints |

Built-in profiles provide useful defaults even when the manifest declares
none:

- `--profile debug`: optimization `none`, `debug_info = true` (`--debug`), no
  extra compiler options.
- `--profile release`: optimization `speed`, `debug_info = false`, compiler
  option `--ipo=aggressive`.

A profile declared in `profiles { ... }` with the same name always takes
precedence over the built-in. Running without `--profile` applies no profile.

Example of switching configuration declaratively:

```altair
project {
  name = "my-app"
  version = "0.1.0"
  sources { include = ["src/**/*.nrqba"] }
  profiles {
    debug {
      optimization = none
      debug_info = true
      compiler_options = ["-O0", "--debug"]
    }
    release {
      optimization = speed
      debug_info = false
      compiler_options = ["-O3", "--ipo=aggressive"]
    }
  }
  output { kind = executable; directory = "build" }
}
```

Then run `altair build --profile debug` or `altair build --profile release`.

## What is not claimed

- Profile selection is static per invocation; there is no conditional logic
  inside the manifest based on host facts, environment, or file contents.
  Host compatibility for output platforms/architectures is checked by the
  planner (`PLAN005`), not by manifest logic.
- There are no user-defined tasks or commands. Altair's task graph is fixed
  for Nirqoba projects.
- `[profile]`-style arbitrary selection is limited to names declared under
  `profiles` plus the built-in `debug` and `release`; anything else reports
  `PLAN002` with the available profiles listed in the hint.

The long-term scripting prerequisites are tracked in [`../TODO.md`](../TODO.md).
