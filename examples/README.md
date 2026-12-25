# Altair Examples

Each directory is a small, real project used by `scripts/acceptance.ps1`.
Examples are compiled and executed during acceptance; the invalid examples
exist to verify that Altair fails honestly and leaves no usable artifact.

| Example | Purpose |
|---|---|
| `minimal` | Smallest single-file executable project. |
| `multi-file` | Entry source importing a second Nirqoba module. |
| `library-linking` | Links a standard Windows import library (`user32`). |
| `debug` | Builds with the `debug` profile through the CLI. |
| `release` | Builds with the `release` profile through the CLI. |
| `custom-compiler-options` | Verified compiler flags from `compiler.options`. |
| `custom-output` | Custom output directory and `output.filename`. |
| `invalid-source` | Manifest is valid; the Nirqoba source is invalid. |
| `invalid-manifest` | Manifest syntax is incomplete. |
| `missing-library` | Requests a library that does not exist. |
| `incremental` | Multi-module project used for unchanged/change rebuild checks. |

Two additional acceptance scenarios are generated rather than committed:
a copy of an example under a path containing spaces, and a project built and
run through an installed `altair` executable resolved from PATH.

All examples target Windows x64, the verified platform for this release
candidate, and assume the Nirqoba compiler is available on PATH.
