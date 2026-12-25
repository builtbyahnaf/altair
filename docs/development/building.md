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

All six registered commands are implemented for Nirqoba projects on Windows
x64 (`init`, `new`, `build`, `plan`, `run`, `clean`):

```powershell
.\altair.exe init [--name <name>] [directory]
.\altair.exe new [--name <name>] <directory>
.\altair.exe plan [--target <name>] [--profile <name>]
.\altair.exe build --dry-run
.\altair.exe build [--target <name>] [--profile <name>] [--clean]
.\altair.exe run [--target <name>] [--profile <name>] [-- <args...>]
.\altair.exe clean
```

`init` and `new` scaffold `build.altair` and `src/main.nrqba` (refusing to
overwrite existing files and cleaning up partial failures); `plan` renders the
build plan without executing anything; `build` discovers the project upward
from the current directory, plans it, executes the sequential incremental
build, and verifies the artifact; `run` additionally executes the verified
artifact with the project root as working directory; `clean` removes only a
safely contained output directory and Altair's build state.

## Test

Run the static check, in-process Nirqoba tests, and executable smoke tests:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test.ps1
```

Additional suites:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\acceptance.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test-install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\benchmark.ps1
```

See [Testing](testing.md) for what each suite covers and how to run the parts
individually.

## Distribution

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\verify-install.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\uninstall.ps1
```

`package.ps1` produces a local `dist\` directory with `altair.exe`, `README.md`,
`LICENSE`, and `SHA256SUMS.txt`; `install.ps1` installs to
`C:\Program Files\Altair` by default with permission checks and optional
user/machine PATH updates. See the
[Windows installation guide](../guides/windows-installation.md).

## Layout

```text
Nirqoba.toml     compiler manifest for building Altair itself
src/             Nirqoba implementation
tests/           in-process test programs run by `nirqoba test`
examples/        real example projects used by the acceptance suite
scripts/         check, build, clean, test, smoke, benchmark, acceptance,
                 package, install, verify-install, uninstall, test-install
docs/            documentation
docs/TODO.md     deferred work and missing Nirqoba capabilities
```

`build.altair` is Altair's own project manifest format, not the compiler
manifest for building Altair itself. `Nirqoba.toml` remains the Nirqoba
compiler's build manifest.
