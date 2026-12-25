#requires -Version 5.1
<#
.SYNOPSIS
    Stages the flat Altair Windows package for the installer.

.DESCRIPTION
    Copies the verified dist\altair.exe, repository README.md and LICENSE into
    a clean staging directory, writes a fresh SHA256SUMS.txt, and verifies the
    staged executable reports the version declared in Nirqoba.toml.
#>
param(
    [Parameter(Mandatory = $true)][string]$RepoRoot,
    [string]$AltairExe = '',
    [string]$StageDir = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = [System.IO.Path]::GetFullPath($RepoRoot)
$installerRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (-not $AltairExe) {
    $AltairExe = Join-Path $repoRoot 'dist\altair.exe'
}
if (-not $StageDir) {
    $StageDir = Join-Path $installerRoot 'dist\package'
}
$AltairExe = [System.IO.Path]::GetFullPath($AltairExe)
$StageDir = [System.IO.Path]::GetFullPath($StageDir)

function Fail([string]$Message) {
    throw "[STAGE] ERROR: $Message"
}

function Require-File([string]$Path, [string]$Description) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        Fail "$Description is missing: $Path"
    }
}

function Get-PackageVersion([string]$ManifestPath) {
    Require-File $ManifestPath 'Nirqoba.toml'
    $text = [System.IO.File]::ReadAllText($ManifestPath)
    $packageMatch = [regex]::Match($text, '(?ms)^\s*\[package\]\s*\r?\n(.*?)(?=^\s*\[|\z)')
    if (-not $packageMatch.Success) {
        Fail "Could not find a [package] section in $ManifestPath"
    }
    $versionMatch = [regex]::Match($packageMatch.Groups[1].Value, '(?m)^\s*version\s*=\s*"([^"]+)"')
    if (-not $versionMatch.Success) {
        Fail "Could not read the package version from $ManifestPath"
    }
    $version = $versionMatch.Groups[1].Value.Trim()
    if (-not $version) { Fail "Package version is empty in $ManifestPath" }
    return $version
}

function Assert-PeX64([string]$Path, [string]$Description) {
    Require-File $Path $Description
    $fs = [System.IO.File]::OpenRead($Path)
    try {
        $br = New-Object System.IO.BinaryReader($fs)
        $len = $fs.Length
        if ($len -lt 0x40) { Fail "$Description is too small to be a PE executable: $Path" }
        $mz = $br.ReadBytes(2)
        if ($mz[0] -ne 0x4D -or $mz[1] -ne 0x5A) {
            Fail "$Description is not a Windows PE executable (missing MZ header): $Path"
        }
        $fs.Position = 0x3C
        $peOffset = $br.ReadUInt32()
        if ($peOffset -lt 0x40 -or ($peOffset + 6) -gt $len) {
            Fail "$Description has an invalid PE header offset: $Path"
        }
        $fs.Position = $peOffset
        $sig = $br.ReadBytes(4)
        if ($sig[0] -ne 0x50 -or $sig[1] -ne 0x45 -or $sig[2] -ne 0x00 -or $sig[3] -ne 0x00) {
            Fail "$Description is not a valid PE executable (missing PE signature): $Path"
        }
        $machine = $br.ReadUInt16()
        if ($machine -ne 0x8664) {
            Fail ("$Description must be a 64-bit x86_64 PE (machine 0x{0:X4}): {1}" -f $machine, $Path)
        }
    } finally {
        $fs.Dispose()
    }
}

$packageVersion = Get-PackageVersion (Join-Path $repoRoot 'Nirqoba.toml')
Write-Host "[STAGE] Package version: $packageVersion"

Assert-PeX64 $AltairExe 'Altair executable'
$readme = Join-Path $repoRoot 'README.md'
$license = Join-Path $repoRoot 'LICENSE'
Require-File $readme 'README.md'
Require-File $license 'LICENSE'

$startInfo = New-Object System.Diagnostics.ProcessStartInfo
$startInfo.FileName = $AltairExe
$startInfo.Arguments = '--version'
$startInfo.WorkingDirectory = $repoRoot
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
$actual = $stdout.Trim()
if ($process.ExitCode -ne 0 -or $actual -ne "altair $packageVersion") {
    Fail ("Packaged executable failed verification (exit {0}). Expected 'altair {1}', got '{2}'. {3}" -f $process.ExitCode, $packageVersion, $actual, $stderr.Trim())
}
Write-Host "[STAGE] Verified executable reports: altair $packageVersion"

if (Test-Path -LiteralPath $StageDir) {
    Remove-Item -LiteralPath $StageDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $StageDir | Out-Null

$stagedExe = Join-Path $StageDir 'altair.exe'
Copy-Item -LiteralPath $AltairExe -Destination $stagedExe -Force
Copy-Item -LiteralPath $readme -Destination (Join-Path $StageDir 'README.md') -Force
Copy-Item -LiteralPath $license -Destination (Join-Path $StageDir 'LICENSE') -Force

$hash = (Get-FileHash -LiteralPath $stagedExe -Algorithm SHA256).Hash.ToLowerInvariant()
$sumsPath = Join-Path $StageDir 'SHA256SUMS.txt'
[System.IO.File]::WriteAllText($sumsPath, "$hash  altair.exe`n", (New-Object System.Text.UTF8Encoding -ArgumentList $false))

Assert-PeX64 $stagedExe 'Staged altair.exe'
foreach ($required in @(
    (Join-Path $StageDir 'altair.exe'),
    (Join-Path $StageDir 'README.md'),
    (Join-Path $StageDir 'LICENSE'),
    (Join-Path $StageDir 'SHA256SUMS.txt')
)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        Fail "Staged package is missing required entry: $required"
    }
}

Write-Host "[STAGE] Staged altair.exe, README.md, LICENSE, SHA256SUMS.txt in $StageDir"
Write-Host "[STAGE] altair.exe sha256: $hash"
