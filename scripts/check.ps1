#requires -Version 5.1
<#
.SYNOPSIS
    Runs a warning-clean static check of the Altair project.

.DESCRIPTION
    Invokes `nirqoba check` with every warning enabled and automatic warning
    confirmation disabled, so redundant imports, unnecessary qualification,
    and other canonical-style warnings fail the check instead of being hidden.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot

Push-Location $repoRoot
try {
    Write-Host "== nirqoba check (all warnings) =="
    & nirqoba check --warnings=all --warning-confirm=never
    $exit = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($exit -eq 0) {
    Write-Host "check: passed with no warnings"
    exit 0
}
Write-Host "check: FAILED (exit $exit)"
exit $exit
