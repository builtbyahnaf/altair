# Altair Windows Installer

Native Win32 installers for the Altair build system. They install the flat
distribution layout (`altair.exe`, `README.md`, `LICENSE`, `SHA256SUMS.txt`)
plus the GUI uninstaller (`uninstall.exe`) into a single install root.

| Executable | Interface | Purpose |
|---|---|---|
| `AltairSetup_x86_64.exe` | GUI wizard | Interactive setup and uninstaller registration |
| `AltairSetupCLI_x86_64.exe` | Console | Scriptable install, uninstall, and payload verification |

Both installers embed the package payload and read no files from the network.
The installer version and output channel come from Altair's `Nirqoba.toml`:
`-beta` goes to `dist\beta\`, `-rc` to `dist\rc\`, and any other version to
`dist\stable\`.

## Build

Prerequisites: MSVC x64 build tools, a Windows 10/11 SDK, Python 3, and an
existing `dist\altair.exe` from `scripts\package.ps1`.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File windows_installer\build_scripts\build_installer.ps1
```

Or run `windows_installer\build_scripts\build_installer_ui.bat`. Pass
`-AltairExe <path>` to package a different `altair.exe`. The build:

1. Reads the version from `Nirqoba.toml`.
2. Stages `altair.exe`, `README.md`, `LICENSE`, and a fresh `SHA256SUMS.txt`
   generated from the staged executable.
3. Compiles and links `uninstall.exe`.
4. Packs the staged files into an `NRQB` payload.
5. Embeds the payload and resources into the GUI and CLI installers.

Build outputs under `windows_installer\dist\` are ignored by git.

## GUI installer

`AltairSetup_x86_64.exe` is a wizard with Welcome, License, Options, Installing,
and Finish pages. On Options you can change the install directory, add Altair
to the system PATH (on by default), and choose the per-user install.

- Default system-wide install: `%ProgramFiles%\Altair` (requires elevation).
- Per-user install: `%LOCALAPPDATA%\Programs\Altair` (no elevation).
- Registers `Altair Build System` under Apps & Features with `uninstall.exe`
  as its uninstall command.
- Adds the install root (not a `bin` subdirectory) to PATH.

Installing over an existing directory is permitted only when it already looks
like an Altair installation. Uninstalling removes Altair's known files, restores
PATH and the Apps & Features entry, removes the directory only when empty, and
keeps unrelated files.

Metadata and verification flags that do not open a window:

```powershell
AltairSetup_x86_64.exe --version
AltairSetup_x86_64.exe --help
AltairSetup_x86_64.exe --check-payload
AltairSetup_x86_64.exe --check-payload --payload path\to\payload.bin
```

## CLI installer

`AltairSetupCLI_x86_64.exe` supports installing, uninstalling, and verifying
the payload without a GUI.

```powershell
AltairSetupCLI_x86_64.exe [action] [options]
```

Actions:

| Action | Meaning |
|---|---|
| *(default)* | Install Altair |
| `--uninstall` | Uninstall Altair |
| `--verify`, `--check-payload` | Validate the payload and exit |
| `--version`, `-V` | Print the installer version |
| `--help`, `-h` | Show usage |

Options:

| Option | Meaning |
|---|---|
| `--dir`, `-d <path>` | Install directory. Defaults to `%ProgramFiles%\Altair`, or `%LOCALAPPDATA%\Programs\Altair` with `--per-user`. |
| `--per-user` | Install or uninstall for the current user without elevation. |
| `--no-path` | Do not modify PATH (install only). |
| `--no-registry` | Do not register in Apps & Features (install only). |
| `--payload`, `-p <file>` | Use a standalone `NRQB` payload instead of the embedded one. |

Exit codes: `0` success, `1` failure, `2` invalid arguments.

System-wide installs and uninstalls request elevation through the Windows
`runas` prompt and wait for the elevated process, returning its exit code. A
cancelled elevation prompt fails with exit code `1`. Per-user operations run
unelevated.

Uninstall removes only Altair's known install files, removes the install root
from PATH and Apps & Features, and removes the directory only when it is empty.
Files the user added to the directory are preserved.

## Payload format

The embedded resource (RCDATA 100) and `--payload` files use the `NRQB` format
produced by `build_scripts\pack_payload.py`: a 4-byte `NRQB` magic, a file
count, then each file's UTF-8 relative path, byte size, and raw bytes. The
packer refuses symlinks, reparse points, invalid Windows path components, and
case-colliding paths. Installers verify payload integrity and path safety
before extracting anything.
