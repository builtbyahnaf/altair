#requires -Version 5.1
param(
    [Parameter(Mandatory = $true)][string]$ManifestFile,
    [Parameter(Mandatory = $true)][string]$OutFile
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $ManifestFile -PathType Leaf)) {
    throw "Manifest file not found: $ManifestFile"
}

$text = [System.IO.File]::ReadAllText($ManifestFile)
$packageMatch = [regex]::Match($text, '(?ms)^\s*\[package\]\s*\r?\n(.*?)(?=^\s*\[|\z)')
if (-not $packageMatch.Success) {
    throw "Could not find a [package] section in '$ManifestFile'."
}
$versionMatch = [regex]::Match($packageMatch.Groups[1].Value, '(?m)^\s*version\s*=\s*"([^"]+)"')
if (-not $versionMatch.Success) {
    throw "Could not read the package version from '$ManifestFile'."
}
$version = $versionMatch.Groups[1].Value.Trim()
if ($version -notmatch '^(\d+)\.(\d+)(?:\.(\d+))?(?:\.(\d+))?(?:-([0-9A-Za-z][0-9A-Za-z.+-]*))?$') {
    throw "Invalid package version in '$ManifestFile': '$version'"
}

$major = $Matches[1]
$minor = $Matches[2]
$patch = if ($Matches[3]) { $Matches[3] } else { '0' }
$build = if ($Matches[4]) { $Matches[4] } else { '0' }
$dotted = "$major.$minor.$patch.$build"

$outDir = Split-Path -Parent $OutFile
if ($outDir -and -not (Test-Path -LiteralPath $outDir)) {
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
}

$content = @"
#pragma once
#define ALTAIR_INSTALLER_VERSION L"$version"
#define ALTAIR_INSTALLER_VERSION_MAJOR $major
#define ALTAIR_INSTALLER_VERSION_MINOR $minor
#define ALTAIR_INSTALLER_VERSION_PATCH $patch
#define ALTAIR_INSTALLER_VERSION_BUILD $build
#define ALTAIR_INSTALLER_VERSION_FILESTRING "$dotted"
"@
[System.IO.File]::WriteAllText($OutFile, $content + "`n", (New-Object System.Text.UTF8Encoding -ArgumentList $false))
Write-Host "[VERSION] Generated $OutFile for $version ($dotted)"
