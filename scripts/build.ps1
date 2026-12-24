#requires -Version 5.1
<#
.SYNOPSIS
    Builds the Altair CLI executable.

.DESCRIPTION
    Runs the Nirqoba compiler in the repository root and verifies that the
    `altair.exe` binary was produced. Compilation errors propagate as a
    non-zero exit code.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $repoRoot "altair.exe"

Push-Location $repoRoot
try {
    if (Test-Path -LiteralPath $exePath) {
        Remove-Item -LiteralPath $exePath -Force
    }
    Write-Host "== nirqoba build =="
    & nirqoba build
    $exit = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($exit -ne 0) {
    Write-Host "build: nirqoba build failed (exit $exit)"
    exit $exit
}
if (-not (Test-Path -LiteralPath $exePath)) {
    Write-Host "build: executable not found at $exePath"
    exit 1
}
Write-Host "build: produced $exePath"
exit 0
