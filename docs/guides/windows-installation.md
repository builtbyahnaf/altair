# Windows Installation and Distribution

Altair `0.1.39-rc` ships as a standalone `altair.exe` built with `nirqoba`
for Windows x64. This guide covers packaging, installing, verifying, PATH
configuration, permissions, and uninstalling.

## Package a local distribution

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package.ps1
```

`scripts\package.ps1` builds `altair.exe` via `scripts\build.ps1`, creates
`dist\`, copies `altair.exe`, `README.md`, and `LICENSE`, writes
`dist\SHA256SUMS.txt`, executes `dist\altair.exe --version`, and verifies the
reported version matches `Nirqoba.toml`. Nothing is uploaded or published;
`dist/` is ignored by git.

## Windows installers

`windows_installer\` builds native Win32 installers for the packaged
distribution. They install the same flat layout (`altair.exe`, `README.md`,
`LICENSE`, `SHA256SUMS.txt`) plus `uninstall.exe`, and read the version and
output channel from `Nirqoba.toml` (`-beta` → `dist\beta\`, `-rc` →
`dist\rc\`, otherwise `dist\stable\`).

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File windows_installer\build_scripts\build_installer.ps1
```

This produces `AltairSetup_x86_64.exe` (GUI wizard) and
`AltairSetupCLI_x86_64.exe` (console installer) under
`windows_installer\dist\<channel>\`. Both embed the payload; neither requires
`scripts\install.ps1` or network access at install time.

GUI installer behavior:

- Welcome, License, Options, Installing, and Finish pages.
- Default system-wide install to `%ProgramFiles%\Altair` with elevation, or
  per-user install to `%LOCALAPPDATA%\Programs\Altair` without elevation.
- Adds the install root to PATH (on by default) and registers
  `Altair Build System` in Apps & Features with `uninstall.exe`.
- `uninstall.exe` removes Altair's known files, restores PATH and the Apps &
  Features entry, and removes the directory only when empty.
- Metadata flags: `--version`, `--help`, `--check-payload` (add
  `--payload <file>` to verify a standalone payload).

CLI installer usage:

```powershell
AltairSetupCLI_x86_64.exe --per-user --dir "$env:LOCALAPPDATA\Programs\Altair"
AltairSetupCLI_x86_64.exe --uninstall --per-user
AltairSetupCLI_x86_64.exe --verify
AltairSetupCLI_x86_64.exe --version
```

Options: `--dir/-d`, `--per-user`, `--no-path`, `--no-registry`,
`--payload/-p`, `--uninstall`, `--verify/--check-payload`, `--version/-V`,
`--help/-h`. Exit codes: `0` success, `1` failure, `2` invalid arguments.
System-wide operations request elevation through the Windows `runas` prompt;
per-user operations stay unelevated. See
[`windows_installer/README.md`](../../windows_installer/README.md) for details.

## Install

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\install.ps1
```

Parameters:

| Parameter | Default | Meaning |
|---|---|---|
| `-InstallDirectory` | `C:\Program Files\Altair` | Destination directory for `altair.exe`. |
| `-Source` | `dist\altair.exe` if present, otherwise repository-root `altair.exe` | Executable to install. |
| `-NoPath` | off | Do not modify PATH. |
| `-PathScope` | `User` | PATH scope: `User` or `Machine` (machine requires elevation). |

Behavior:

- Uses `dist\altair.exe` when packaged, otherwise the built root executable;
  installs nothing if neither exists.
- Checks whether the destination directory (or its nearest existing parent) is
  writable before writing. If not, it reports the permission problem, does not
  attempt silent elevation or ACL changes, and prints the per-user command:
  `scripts\install.ps1 -InstallDirectory "$env:LOCALAPPDATA\Programs\Altair"`.
- Creates the directory if needed, copies to a temporary sibling
  (`altair.exe.<guid>.tmp`), then replaces `altair.exe` so a failed copy cannot
  leave a partial executable. Unrelated files in the directory are preserved.
- Runs the installed `--version` and verifies it matches `Nirqoba.toml`.
- Unless `-NoPath`, appends the install directory to the selected PATH scope
  idempotently (existing entries are preserved). A running shell may need to
  reload its environment variables to see the change.

## Verify

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\verify-install.ps1
```

Parameters: `-InstallDirectory`, `-ExpectedVersion` (default read from
`Nirqoba.toml`), and `-RequirePath`.

It checks:

- `altair.exe` exists in the install directory.
- `altair --version` prints `altair <expected version>` and exits 0.
- `altair --help` advertises the implemented commands.
- If `altair` is resolvable through the current PATH, the resolved path matches
  the installation directory. Presence on PATH is reported; `-RequirePath`
  makes it mandatory.

## Test installation in isolation

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\test-install.ps1
```

This test never modifies the real user or machine PATH. It installs into a
temporary directory whose path contains spaces with `-NoPath`, verifies the
installation, prepends the install directory to the process-local `$env:Path`,
resolves `altair` from an arbitrary working directory, runs
`altair new "Installed Demo"`, builds and runs it with
`--profile debug` and `--profile release`, checks `Hello from installed-demo!`,
and uninstalls while confirming that unrelated files survive and that a
repeated uninstall removes the now-empty directory. The original `$env:Path`
is restored in a `finally` block.

## PATH and permissions notes

- The default machine-wide directory `C:\Program Files\Altair` normally
  requires an elevated PowerShell. The installer reports this instead of
  elevating silently.
- For a per-user install without elevation:

  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File scripts\install.ps1 -InstallDirectory "$env:LOCALAPPDATA\Programs\Altair"
  ```

- To change machine PATH, pass `-PathScope Machine` from an elevated session.
- Ordinary tests and acceptance never alter the real system PATH; they use
  `-NoPath` and process-local PATH changes.

## Uninstall

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\uninstall.ps1
```

Parameters: `-InstallDirectory`, `-NoPath`, `-PathScope`.

- Removes only `altair.exe`; other files in the directory are preserved and
  reported.
- Removes the directory only when it is empty.
- Removes the install directory entry from the selected PATH scope
  idempotently unless `-NoPath`.
- A missing installation is not an error. Permission failures are reported with
  an elevation hint.

## Distribution contents

After `scripts\package.ps1`:

```text
dist\
  altair.exe        verified standalone executable
  README.md         project overview
  LICENSE           project license
  SHA256SUMS.txt    SHA-256 checksums for the packaged files
```

`SHA256SUMS.txt` can be checked with PowerShell:

```powershell
Get-FileHash .\dist\altair.exe -Algorithm SHA256
```
