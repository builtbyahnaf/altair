#requires -Version 5.1
<#
.SYNOPSIS
    Verifies an installed Altair executable.

.DESCRIPTION
    Checks that `altair.exe` exists in `-InstallDirectory`, that running it
    reports the expected version from `Nirqoba.toml` (or `-ExpectedVersion`),
    and that global help advertises the implemented commands. If `altair` is
    resolvable through the current PATH, the resolved path must match the
    installation directory. Presence on PATH is reported but is not required
    unless `-RequirePath` is passed.
#>

param(
    [string]$InstallDirectory = "C:\Program Files\Altair",
    [string]$ExpectedVersion = "",
    [switch]$RequirePath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$installedExe = Join-Path $InstallDirectory "altair.exe"
$failed = $false

if (-not (Test-Path -LiteralPath $installedExe -PathType Leaf)) {
    Write-Host "verify-install: altair.exe not found at $installedExe"
    exit 1
}

if ($ExpectedVersion -eq "") {
    $tomlPath = Join-Path $repoRoot "Nirqoba.toml"
    if (Test-Path -LiteralPath $tomlPath) {
        $tomlText = [System.IO.File]::ReadAllText($tomlPath)
        $versionMatch = [regex]::Match($tomlText, '(?m)^version\s*=\s*"([^"]+)"')
        if ($versionMatch.Success) {
            $ExpectedVersion = $versionMatch.Groups[1].Value
        }
    }
}

function Invoke-Installed {
    param([string[]]$Arguments)
    $startInfo = New-Object System.Diagnostics.ProcessStartInfo
    $startInfo.FileName = $installedExe
    $startInfo.Arguments = ($Arguments -join " ")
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
    return [pscustomobject]@{ ExitCode = $process.ExitCode; Stdout = $stdout; Stderr = $stderr }
}

$versionResult = Invoke-Installed -Arguments @("--version")
if ($versionResult.ExitCode -ne 0) {
    Write-Host "verify-install: --version failed (exit $($versionResult.ExitCode)): $($versionResult.Stderr)"
    $failed = $true
}
elseif ($ExpectedVersion -ne "" -and $versionResult.Stdout.Trim() -ne "altair $ExpectedVersion") {
    Write-Host "verify-install: version mismatch: expected 'altair $ExpectedVersion', got '$($versionResult.Stdout.Trim())'"
    $failed = $true
}

$helpResult = Invoke-Installed -Arguments @("--help")
if ($helpResult.ExitCode -ne 0) {
    Write-Host "verify-install: --help failed (exit $($helpResult.ExitCode))"
    $failed = $true
}
else {
    foreach ($commandName in @("init", "new", "build", "plan", "run", "clean")) {
        if (-not $helpResult.Stdout.Contains("  $commandName ")) {
            Write-Host "verify-install: --help does not list the '$commandName' command"
            $failed = $true
        }
    }
}

$resolved = Get-Command altair -ErrorAction SilentlyContinue
if ($null -eq $resolved) {
    if ($RequirePath) {
        Write-Host "verify-install: 'altair' is not resolvable through PATH"
        $failed = $true
    }
    else {
        Write-Host "verify-install: note: 'altair' is not on the current PATH"
    }
}
else {
    $resolvedPath = [System.IO.Path]::GetFullPath($resolved.Source)
    $expectedPath = [System.IO.Path]::GetFullPath($installedExe)
    if (-not $resolvedPath.Equals($expectedPath, [System.StringComparison]::OrdinalIgnoreCase)) {
        Write-Host "verify-install: PATH resolves 'altair' to '$resolvedPath', not '$expectedPath'"
        $failed = $true
    }
}

if ($failed) {
    Write-Host "verify-install: FAILED"
    exit 1
}
$versionLabel = "version not checked"
if ($ExpectedVersion -ne "") {
    $versionLabel = "altair $ExpectedVersion"
}
Write-Host "verify-install: ok ($installedExe, $versionLabel)"
exit 0
