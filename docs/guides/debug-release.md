# Debug and Release Builds

Altair supports named build profiles and two built-in profiles, `debug` and
`release`. This guide describes how profiles map to compiler settings and how
to use them with `altair plan`, `altair build`, and `altair run`.

## Selecting a profile

```powershell
altair plan --profile debug
altair build --profile release
altair run --profile debug
```

Validation and defaults:

- Without `--profile`, no profile is applied: no optimization or debug flags
  are added by Altair, and the plan's `profile` is empty.
- A profile name declared under `profiles { ... }` is used exactly as declared.
- If the requested name is not declared, `debug` and `release` fall back to the
  built-in definitions below.
- Any other name fails planning with `PLAN002` and a hint listing declared
  profiles plus any undeclared built-in ones.

Profile selection is part of the task fingerprint and build-state association,
so switching profiles rebuilds the affected tasks and keeps each profile's
state separate.

## Built-in profiles

| Profile | Optimization | `debug_info` | Compiler options added |
|---|---|---|---|
| `debug` | `none` | `true` | none |
| `release` | `speed` | `false` | `--ipo=aggressive` |

Built-ins are used only when the manifest does not declare a profile of that
name.

## Declaring profiles

```altair
project {
  name = "example-debug"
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
    }
  }
  output { kind = executable; directory = "build" }
}
```

Profile properties are optional:

| Property | Values | Effect |
|---|---|---|
| `optimization` | `none`, `speed`, `size` | Applied as a compiler optimization flag when the profile is selected |
| `debug_info` | `true`, `false` | `true` enables `--debug` for the selected profile |
| `compiler_options` | Array of non-empty strings | Appended to `compiler.options`; validated with the same self-contained flag rules |
| `linker_options` | Array of non-empty strings | Appended to `linker.options`; forwarded as `--link-arg <entry>` |

Global `compiler.options` and `linker.options` are applied first, then the
profile's options are appended in declaration order. Profile `compiler_options`
entries that are empty report `SEM010`; unsupported or control flags report
`SEM014`.

The `examples/debug` and `examples/release` projects demonstrate both styles
and are built and executed by `scripts/acceptance.ps1`.

## What Altair verifies

- `altair plan --profile debug|release` reports the selected profile and
  effective compiler arguments.
- `altair build --profile debug` and `--profile release` produce the configured
  executable and verify its presence before reporting success.
- `altair run --profile debug` and `--profile release` build incrementally,
  execute the artifact, and propagate its exit code.
- Compiler flags are restricted to verified self-contained Nirqoba 1.1 flags
  (see the [language reference](../language/reference.md#compiler-and-linker-options)).
  Altair forwards only explicit argument vectors and never invokes a shell.

## Limitations

- Optimization is exposed through verified compiler flags only; there is no
  separate debug-symbol format or strip setting.
- No procedural script can branch on the profile; see
  [scripting and configuration](../language/scripting.md).
- Profiles affect compiler/linker options, not a separate output directory by
  default. Use separate output paths or `altair clean` between profiles if you
  need distinct artifacts; incremental state is associated with the profile, so
  switching profiles triggers a rebuild.
