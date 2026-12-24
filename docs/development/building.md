# Building Altair

## Prerequisites

- The Nirqoba toolchain, verified against **Nirqoba 1.1-stable** on Windows x64
  (`x86_64-pc-windows-msvc`), available on `PATH` as `nirqoba`.
- PowerShell 5.1 or later to run the helper scripts.

Windows x64 is the only verified build target. The host fact is declared in
`src/platform/host.nrqba`; other platforms are not claimed to work until
validated.

## Build

From the repository root:

```powershell
nirqoba build
```

The compiler reads `Nirqoba.toml` and produces `altair.exe` in the repository
root. Compiled artifacts (`*.exe`, `*.obj`, `*.pdb`, and similar) are ignored by
git.

Helper scripts:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\clean.ps1
```

`scripts\build.ps1` removes any stale executable, builds, and verifies the
output exists. `scripts\clean.ps1` removes `altair.exe` and `build/`.

To check without linking an executable, with all warnings enabled and no
automatic confirmation:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check.ps1
```

## Run

```powershell
.\altair.exe --help
.\altair.exe --version
.\altair.exe build
```

Commands `init`, `new`, `build`, and `clean` are registered but not implemented;
they print a `CLI010` diagnostic to stderr and exit with code 3. Phase 4 build
planning is available through the `src/build/` API and `plan_render` for tests
and inspection; no CLI command executes plans or produces build artifacts yet.

## Test

Run the static check, in-process Nirqoba tests, and executable smoke tests:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

See [Testing](testing.md) for what each suite covers and how to run the parts
individually.

## Layout

```text
Nirqoba.toml     compiler manifest for building Altair itself
src/             Nirqoba implementation
tests/           in-process test programs run by `nirqoba test`
scripts/         check, build, clean, test, and smoke scripts
docs/            documentation
docs/TODO.md     deferred work and missing Nirqoba capabilities
```

`build.altair` is Altair's own project manifest format, not the compiler
manifest for building Altair itself. `Nirqoba.toml` remains the Nirqoba
compiler's build manifest.
