#requires -Version 5.1
<#
.SYNOPSIS
    Removes generated Altair build artifacts.

.DESCRIPTION
    Deletes the compiled `altair.exe` and the local `build/` output directory
    inside this repository. Source, tests, scripts, and documentation are never
    modified. Missing artifacts are not an error.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $repoRoot "altair.exe"
$buildDir = Join-Path $repoRoot "build"
$removed = 0

if (Test-Path -LiteralPath $exePath) {
    Remove-Item -LiteralPath $exePath -Force
    $removed += 1
    Write-Host "clean: removed altair.exe"
}
if (Test-Path -LiteralPath $buildDir) {
    Remove-Item -LiteralPath $buildDir -Recurse -Force
    $removed += 1
    Write-Host "clean: removed build/"
}

if ($removed -eq 0) {
    Write-Host "clean: nothing to remove"
}
exit 0
