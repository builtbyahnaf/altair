# Library Linking

Altair can forward external libraries and raw linker arguments to the Nirqoba
compiler. This guide covers the supported manifest settings, what is verified,
and what remains limited.

## Configuration

```altair
project {
  name = "example-library-linking"
  version = "0.1.0"
  sources { include = ["src/**/*.nrqba"] }
  output { kind = executable; directory = "build" }
  linker {
    libraries = ["user32"]
  }
}
```

- `linker.libraries` accepts an array of strings. Each entry is either:
  - a plain library name (for example `user32`), or
  - a path containing `/` or `\`, which is resolved relative to the project
    root (or kept absolute) using the normal manifest path rules.
- Entries are forwarded in declaration order as repeated
  `--link-lib <library>` arguments to `nirqoba build`.
- `linker.options` accepts an array of strings; each entry is forwarded as a
  separate `--link-arg <entry>` pair. `linker.options` is also accepted inside
  a profile and appended after the global options.
- `compiler.module_paths` accepts manifest-relative directories (resolved and
  normalized against the project root) and forwards each as
  `--module-path <dir>`.

All arguments are passed as an explicit argument vector; no shell is involved.

## Ordering and validation

1. Compiler options (self-contained Nirqoba flags) are validated against the
   verified 1.1 flag set. Empty entries report `SEM010`; unsupported,
   separated-value, or Altair-controlled options (such as `-o`, `--emit`,
   `--module-path`, `--link-lib`, `--link-arg`) report `SEM014` with a hint.
2. Effective compiler options are forwarded before module paths and linking
   arguments.
3. `linker.libraries` entries are forwarded as `--link-lib <lib>`; `linker.options`
   entries follow as `--link-arg <arg>`.
4. `linker.libraries` names reject whitespace, control characters, and
   `<>:"|?*/`; empty entries report `SEM010` and invalid names report `SEM010`.

`compiler.module_paths` and `linker.libraries` participate in task fingerprints
(fingerprint version v2), so changing them invalidates the build.

## Missing libraries

A missing library is reported by the compiler/linker as `NRQ5005`; Altair
propagates the compiler output on stderr and exits with failure, for example:

```text
error[NRQ5005]: could not find library 'altair_missing_library_xyz'
```

See `examples/missing-library`.

## Supported and unsupported

Supported and verified:

- Linking external static/import libraries and Windows system import libraries
  such as `user32` into a whole-program executable.
- Passing raw linker options through `linker.options` when a library needs
  additional linker arguments.
- Module search directories through `compiler.module_paths`.

Not supported:

- Building `static-library` or `shared-library` artifacts from a Nirqoba
  project. The verified Nirqoba 1.1 compiler workflow is whole-program
  executable compilation: it provides no verified archive-creation step, and
  compiling an object with a second `main` or linking a duplicate object fails.
  The planner rejects non-executable output kinds with `PLAN004` before any
  task runs.
- Library search-directory flags: Nirqoba 1.1 has no verified flag for a
  library search path. Pass a full or manifest-relative library file path in
  `linker.libraries` instead.
- Cross-language linking of C/C++ objects from `external` blocks; those blocks
  remain validated configuration only.

The exact prerequisites for library artifact creation are recorded in
[`../TODO.md`](../TODO.md).
