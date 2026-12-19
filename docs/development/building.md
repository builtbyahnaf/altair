# Building Altair

## Prerequisites

- The Nirqoba toolchain, verified against Nirqoba 1.0-stable on Windows x64
  (`x86_64-pc-windows-msvc`), available on `PATH` as `nirqoba`.
- PowerShell 5.1 or later to run the test scripts.

Windows x64 is currently the only verified build target because standard-error
output uses an isolated Win32 integration in `src/platform/console.nrqba`. See
root `TODO.md` for the missing portable Nirqoba capability.

## Build

From the repository root:

```powershell
nirqoba build
```

The compiler reads `Nirqoba.toml` and produces `altair.exe` in the repository
root. Compiled artifacts (`*.exe`, `*.obj`, and similar) are ignored by git.

To check without linking an executable:

```powershell
nirqoba check
```

## Run

```powershell
.\altair.exe --help
.\altair.exe --version
.\altair.exe build
```

Commands `init`, `new`, `build`, and `clean` are registered but not implemented;
they print a `CLI010` diagnostic to stderr and exit with code 3.

## Test

Run both the in-process Nirqoba tests and the executable smoke tests:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

See [Testing](testing.md) for what each suite covers and how to run the parts
individually.

## Layout

```text
Nirqoba.toml     project manifest ([package] and [bin] sections)
src/             Nirqoba implementation
tests/           in-process test programs run by `nirqoba test`
scripts/         test runner and executable smoke tests
docs/            documentation
TODO.md          deferred work and missing Nirqoba capabilities
```

The product manifest filename `altair.toml` is not implemented in Phase 01;
`Nirqoba.toml` is the compiler's build manifest for Altair itself.
