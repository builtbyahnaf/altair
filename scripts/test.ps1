#requires -Version 5.1
<#
.SYNOPSIS
    Runs the complete Altair test suite.

.DESCRIPTION
    Runs the Nirqoba unit/integration test programs under tests/ and then the
    executable-level CLI smoke tests in scripts/smoke.ps1.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot

Push-Location $repoRoot
try {
    Write-Host "== Nirqoba test programs =="
    & nirqoba test
    $unitExit = $LASTEXITCODE
}
finally {
    Pop-Location
}

Write-Host ""
Write-Host "== CLI smoke tests =="
& (Join-Path $PSScriptRoot "smoke.ps1")
$smokeExit = $LASTEXITCODE

Write-Host ""
if ($unitExit -eq 0 -and $smokeExit -eq 0) {
    Write-Host "test: all suites passed"
    exit 0
}
Write-Host "test: FAILED (nirqoba test exit $unitExit, smoke exit $smokeExit)"
exit 1
