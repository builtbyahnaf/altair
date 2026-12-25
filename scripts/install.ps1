#requires -Version 5.1
<#
.SYNOPSIS
    Installs altair.exe into a stable directory and optionally adds it to PATH.

.DESCRIPTION
    Copies the standalone altair executable into `-InstallDirectory`
    (default: `C:\Program Files\Altair`) and verifies that the installed copy
    reports the version declared in `Nirqoba.toml`.

    Permission handling: before writing, the target directory (or its nearest
    existing parent) must be writable. When it is not, the script reports the
    permission problem, explains that an elevated PowerShell session is needed
    for machine-wide locations, and suggests a per-user directory
    (`$env:LOCALAPPDATA\Programs\Altair`). It never attempts silent elevation
    and never changes ACLs.

    By default the install directory is appended to the current user's PATH
    idempotently (existing entries are preserved). Pass `-NoPath` to skip PATH
    changes. Use `-PathScope Machine` from an elevated shell for the machine
    PATH. Existing unrelated files in the install directory are preserved.
#>

param(
    [string]$InstallDirectory = "C:\Program Files\Altair",
    [string]$Source = "",
    [switch]$NoPath,
    [ValidateSet("User", "Machine")]
    [string]$PathScope = "User"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot

if ($Source -eq "") {
    $packaged = Join-Path $repoRoot "dist\altair.exe"
    $built = Join-Path $repoRoot "altair.exe"
    if (Test-Path -LiteralPath $packaged) {
        $Source = $packaged
    }
    elseif (Test-Path -LiteralPath $built) {
        $Source = $built
    }
    else {
        Write-Host "install: no altair.exe found; run scripts\package.ps1 or scripts\build.ps1 first"
        exit 1
    }
}
if (-not (Test-Path -LiteralPath $Source -PathType Leaf)) {
    Write-Host "install: source executable not found at $Source"
    exit 1
}

if (-not [System.IO.Path]::IsPathRooted($InstallDirectory)) {
    $InstallDirectory = Join-Path (Get-Location).Path $InstallDirectory
}
$InstallDirectory = [System.IO.Path]::GetFullPath($InstallDirectory)

function Get-NearestExistingParent {
    param([string]$Path)
    $current = $Path
    while ($current -ne "" -and -not (Test-Path -LiteralPath $current)) {
        $parent = Split-Path -Parent $current
        if ($parent -eq $current) {
            return $null
        }
        $current = $parent
    }
    return $current
}

function Test-DirectoryWritable {
    param([string]$Path)
    try {
        $probe = Join-Path $Path ("altair-write-probe-" + [Guid]::NewGuid().ToString("N") + ".tmp")
        [System.IO.File]::WriteAllText($probe, "")
        Remove-Item -LiteralPath $probe -Force -ErrorAction SilentlyContinue
        return $true
    }
    catch {
        return $false
    }
}

$existingParent = Get-NearestExistingParent $InstallDirectory
if ($null -eq $existingParent -or -not (Test-DirectoryWritable $existingParent)) {
    $isAdmin = $false
    try {
        $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
        $principal = New-Object Security.Principal.WindowsPrincipal($identity)
        $isAdmin = $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    }
    catch {
        $isAdmin = $false
    }
    Write-Host "install: permission denied for '$InstallDirectory'"
    Write-Host "  The nearest existing directory '$existingParent' is not writable by this account."
    if (-not $isAdmin) {
        Write-Host "  Install machine-wide from an elevated PowerShell, or install per-user with:"
        Write-Host "    powershell -NoProfile -ExecutionPolicy Bypass -File scripts\install.ps1 -InstallDirectory `"$env:LOCALAPPDATA\Programs\Altair`""
    }
    else {
        Write-Host "  The directory is not writable even though this process is elevated; check its ACLs."
    }
    exit 1
}

if (-not (Test-Path -LiteralPath $InstallDirectory)) {
    try {
        New-Item -ItemType Directory -Path $InstallDirectory -Force -ErrorAction Stop | Out-Null
    }
    catch {
        Write-Host "install: could not create '$InstallDirectory': $($_.Exception.Message)"
        exit 1
    }
}

$installedExe = Join-Path $InstallDirectory "altair.exe"
if (-not (Test-DirectoryWritable $InstallDirectory)) {
    Write-Host "install: permission denied writing to '$InstallDirectory'"
    exit 1
}
# Copy to a sibling temp file and replace, so a failed copy cannot leave a
# partially written executable installed.
$staging = Join-Path $InstallDirectory ("altair.exe." + [Guid]::NewGuid().ToString("N") + ".tmp")
try {
    Copy-Item -LiteralPath $Source -Destination $staging -Force -ErrorAction Stop
    if (Test-Path -LiteralPath $installedExe) {
        Remove-Item -LiteralPath $installedExe -Force -ErrorAction Stop
    }
    Move-Item -LiteralPath $staging -Destination $installedExe -Force -ErrorAction Stop
}
catch {
    if (Test-Path -LiteralPath $staging) {
        Remove-Item -LiteralPath $staging -Force -ErrorAction SilentlyContinue
    }
    Write-Host "install: failed to copy altair.exe to '$installedExe': $($_.Exception.Message)"
    exit 1
}

$tomlPath = Join-Path $repoRoot "Nirqoba.toml"
$expectedVersion = ""
if (Test-Path -LiteralPath $tomlPath) {
    $tomlText = [System.IO.File]::ReadAllText($tomlPath)
    $versionMatch = [regex]::Match($tomlText, '(?m)^version\s*=\s*"([^"]+)"')
    if ($versionMatch.Success) {
        $expectedVersion = $versionMatch.Groups[1].Value
    }
}

$startInfo = New-Object System.Diagnostics.ProcessStartInfo
$startInfo.FileName = $installedExe
$startInfo.Arguments = "--version"
$startInfo.WorkingDirectory = $InstallDirectory
$startInfo.UseShellExecute = $false
$startInfo.RedirectStandardOutput = $true
$startInfo.RedirectStandardError = $true
$startInfo.CreateNoWindow = $true
$process = New-Object System.Diagnostics.Process
$process.StartInfo = $startInfo
[void]$process.Start()
$stdout = $process.StandardOutput.ReadToEnd()
$stderr = $process.StandardError.ReadToEnd()
$process.WaitForExit()
$actualVersion = $stdout.Trim()
if ($process.ExitCode -ne 0) {
    Write-Host "install: installed executable failed to run (exit $($process.ExitCode)): $stderr"
    exit 1
}
if ($expectedVersion -ne "" -and $actualVersion -ne "altair $expectedVersion") {
    Write-Host "install: installed executable reports '$actualVersion', expected 'altair $expectedVersion'"
    exit 1
}

if (-not $NoPath) {
    $environmentScope = "User"
    $registryScope = [EnvironmentVariableTarget]::User
    if ($PathScope -eq "Machine") {
        $environmentScope = "Machine"
        $registryScope = [EnvironmentVariableTarget]::Machine
    }
    $currentPath = [Environment]::GetEnvironmentVariable("Path", $registryScope)
    if ($null -eq $currentPath) {
        $currentPath = ""
    }
    $entries = New-Object System.Collections.Generic.List[string]
    foreach ($entry in ($currentPath -split ";")) {
        if ($entry.Trim() -ne "") {
            $entries.Add($entry)
        }
    }
    $normalizedTarget = $InstallDirectory.TrimEnd("\")
    $alreadyPresent = $false
    foreach ($entry in $entries) {
        if ($entry.TrimEnd("\").Equals($normalizedTarget, [System.StringComparison]::OrdinalIgnoreCase)) {
            $alreadyPresent = $true
            break
        }
    }
    if (-not $alreadyPresent) {
        $entries.Add($InstallDirectory)
        try {
            [Environment]::SetEnvironmentVariable("Path", ($entries -join ";"), $registryScope)
            Write-Host "install: added '$InstallDirectory' to the $environmentScope PATH"
            Write-Host "install: open a new terminal for the PATH change to take effect"
        }
        catch {
            Write-Host "install: could not update the $environmentScope PATH: $($_.Exception.Message)"
            Write-Host "  altair.exe is installed at $installedExe; add '$InstallDirectory' to PATH manually."
            exit 1
        }
    }
    else {
        Write-Host "install: '$InstallDirectory' is already on the $environmentScope PATH"
    }
}

Write-Host "install: installed $installedExe ($actualVersion)"
if ($NoPath) {
    Write-Host "install: PATH was not modified (-NoPath)"
}
exit 0
