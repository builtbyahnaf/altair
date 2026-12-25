#requires -Version 5.1
<#
.SYNOPSIS
    Builds the distributable Altair release directory.

.DESCRIPTION
    Compiles altair.exe with `nirqoba build` (through scripts/build.ps1),
    then copies the standalone executable, README, and LICENSE into `dist/`.
    The packaged executable is executed and checked against the version in
    `Nirqoba.toml` before the packaging step succeeds. Nothing is uploaded or
    published; distribution is a local verified directory.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$buildExe = Join-Path $repoRoot "altair.exe"
$distDir = Join-Path $repoRoot "dist"
$distExe = Join-Path $distDir "altair.exe"

& (Join-Path $PSScriptRoot "build.ps1")
$buildExit = $LASTEXITCODE
if ($buildExit -ne 0) {
    Write-Host "package: building altair.exe failed (exit $buildExit)"
    exit $buildExit
}

$tomlPath = Join-Path $repoRoot "Nirqoba.toml"
$tomlText = [System.IO.File]::ReadAllText($tomlPath)
$versionMatch = [regex]::Match($tomlText, '(?m)^version\s*=\s*"([^"]+)"')
if (-not $versionMatch.Success) {
    Write-Host "package: could not read the package version from $tomlPath"
    exit 1
}
$version = $versionMatch.Groups[1].Value

if (-not (Test-Path -LiteralPath $distDir)) {
    New-Item -ItemType Directory -Path $distDir -Force | Out-Null
}
Copy-Item -LiteralPath $buildExe -Destination $distExe -Force
foreach ($extra in @("README.md", "LICENSE")) {
    $source = Join-Path $repoRoot $extra
    if (Test-Path -LiteralPath $source) {
        Copy-Item -LiteralPath $source -Destination (Join-Path $distDir $extra) -Force
    }
}

$startInfo = New-Object System.Diagnostics.ProcessStartInfo
$startInfo.FileName = $distExe
$startInfo.Arguments = "--version"
$startInfo.WorkingDirectory = $distDir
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
if ($process.ExitCode -ne 0 -or $actual -ne "altair $version") {
    Write-Host "package: packaged executable failed verification (exit $($process.ExitCode))"
    Write-Host "  expected: altair $version"
    Write-Host "  actual:   $actual"
    if ($stderr -ne "") {
        Write-Host $stderr
    }
    exit 1
}

$hash = (Get-FileHash -LiteralPath $distExe -Algorithm SHA256).Hash.ToLowerInvariant()
$sumsPath = Join-Path $distDir "SHA256SUMS.txt"
$hashText = "$hash  altair.exe`n"
[System.IO.File]::WriteAllText($sumsPath, $hashText, (New-Object System.Text.UTF8Encoding -ArgumentList $false))

Write-Host "package: produced $distExe (altair $version)"
Write-Host "package: sha256 $hash"
exit 0
