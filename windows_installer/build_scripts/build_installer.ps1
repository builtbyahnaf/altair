#requires -Version 5.1
<#
.SYNOPSIS
    Builds the Altair Windows GUI and CLI installers.

.DESCRIPTION
    Reads the package version from Nirqoba.toml, stages dist\altair.exe plus
    README.md, LICENSE, and a fresh SHA256SUMS.txt, builds uninstall.exe,
    packs the NRQB payload, and embeds it into AltairSetup_x86_64.exe and
    AltairSetupCLI_x86_64.exe. Output goes to windows_installer\dist\<channel>.
#>
param(
    [string]$AltairExe = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$installerRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$srcDir = Join-Path $installerRoot 'src'
$assetsDir = Join-Path $installerRoot 'assets'
$manifestPath = Join-Path $repoRoot 'Nirqoba.toml'

if (-not $AltairExe) {
    $AltairExe = Join-Path $repoRoot 'dist\altair.exe'
}
$AltairExe = [System.IO.Path]::GetFullPath($AltairExe)
if (-not (Test-Path -LiteralPath $AltairExe -PathType Leaf)) {
    throw "Altair executable not found: $AltairExe. Run scripts\package.ps1 first or pass -AltairExe."
}

function Fail([string]$Message) {
    throw "[BUILD] ERROR: $Message"
}

function Invoke-Native([string]$FilePath, [string[]]$Arguments) {
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code ${LASTEXITCODE}: $FilePath"
    }
}

function Read-PackageVersion([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        Fail "Manifest not found: $Path"
    }
    $text = [System.IO.File]::ReadAllText($Path)
    $packageMatch = [regex]::Match($text, '(?ms)^\s*\[package\]\s*\r?\n(.*?)(?=^\s*\[|\z)')
    if (-not $packageMatch.Success) {
        Fail "Could not find a [package] section in $Path"
    }
    $versionMatch = [regex]::Match($packageMatch.Groups[1].Value, '(?m)^\s*version\s*=\s*"([^"]+)"')
    if (-not $versionMatch.Success) {
        Fail "Could not read the package version from $Path"
    }
    return $versionMatch.Groups[1].Value.Trim()
}

function Find-Msvc {
    $vsCandidates = New-Object System.Collections.Generic.List[string]
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $found = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($LASTEXITCODE -eq 0 -and $found) {
            foreach ($line in @($found)) {
                if ($line -and $line.Trim()) { $vsCandidates.Add($line.Trim()) }
            }
        }
    }
    foreach ($fallback in @(
        'C:\Program Files\Microsoft Visual Studio\18\BuildTools',
        'C:\Program Files\Microsoft Visual Studio\2022\BuildTools',
        'C:\Program Files\Microsoft Visual Studio\2022\Community',
        'C:\Program Files\Microsoft Visual Studio\2022\Professional',
        'C:\Program Files\Microsoft Visual Studio\2022\Enterprise'
    )) {
        $vsCandidates.Add($fallback)
    }

    foreach ($vs in ($vsCandidates | Select-Object -Unique)) {
        $msvcRoot = Join-Path $vs 'VC\Tools\MSVC'
        if (-not (Test-Path -LiteralPath $msvcRoot -PathType Container)) { continue }
        $versions = Get-ChildItem -LiteralPath $msvcRoot -Directory |
            Sort-Object Name -Descending
        foreach ($ver in $versions) {
            $bin = Join-Path $ver.FullName 'bin\Hostx64\x64'
            $cl = Join-Path $bin 'cl.exe'
            $link = Join-Path $bin 'link.exe'
            if ((Test-Path -LiteralPath $cl -PathType Leaf) -and
                (Test-Path -LiteralPath $link -PathType Leaf)) {
                return @{
                    Cl = $cl
                    Link = $link
                    Inc = Join-Path $ver.FullName 'include'
                    Lib = Join-Path $ver.FullName 'lib\x64'
                }
            }
        }
    }
    Fail 'MSVC x64 compiler/linker were not found. Install the Visual Studio C++ build tools.'
}

function Find-WindowsSdk {
    $roots = New-Object System.Collections.Generic.List[string]
    if ($env:WindowsSdkDir) { $roots.Add($env:WindowsSdkDir) }
    $roots.Add('C:\Program Files (x86)\Windows Kits\10')
    foreach ($root in ($roots | Select-Object -Unique)) {
        $includeRoot = Join-Path $root 'Include'
        if (-not (Test-Path -LiteralPath $includeRoot -PathType Container)) { continue }
        $versions = Get-ChildItem -LiteralPath $includeRoot -Directory |
            Where-Object {
                (Test-Path -LiteralPath (Join-Path $_.FullName 'um\Windows.h') -PathType Leaf) -and
                (Test-Path -LiteralPath (Join-Path $root "bin\$($_.Name)\x64\rc.exe") -PathType Leaf)
            } | Sort-Object Name -Descending
        foreach ($ver in $versions) {
            return @{
                Version = $ver.Name
                Rc = Join-Path $root "bin\$($ver.Name)\x64\rc.exe"
                Inc = $ver.FullName
                Lib = Join-Path $root "Lib\$($ver.Name)"
            }
        }
    }
    Fail 'Windows SDK (rc.exe and headers/libs) was not found.'
}

function Compile-Object([string]$Source, [string]$Object, [string]$Name, [switch]$NoLtcG) {
    $clArgs = @(
        '/nologo', '/W3', '/WX-', '/O2', '/Oi'
    )
    if (-not $NoLtcG) { $clArgs += '/GL' }
    $clArgs += @(
        '/DNDEBUG', '/DUNICODE', '/D_UNICODE', '/utf-8', '/EHsc', '/MD', '/std:c++17',
        "/I$outDir", "/I$srcDir", "/I$($msvc.Inc)", "/I$($sdk.Inc)\ucrt", "/I$($sdk.Inc)\um",
        "/I$($sdk.Inc)\shared", "/I$($sdk.Inc)\winrt",
        "/Fo$Object", '/c', $Source
    )
    Write-Host "[BUILD] Compiling $Name..."
    Invoke-Native $msvc.Cl $clArgs
}

function Compile-Resource([string]$ResourceScript, [string]$ResourceObject, [string]$Name) {
    $rcArgs = @(
        '/nologo', '/fo', $ResourceObject,
        '/I', $outDir, '/I', $srcDir, '/I', $assetsDir,
        '/I', (Join-Path $sdk.Inc 'um'), '/I', (Join-Path $sdk.Inc 'shared'),
        $ResourceScript
    )
    Write-Host "[BUILD] Compiling $Name resources..."
    Invoke-Native $sdk.Rc $rcArgs
}

function Link-Binary([string]$Subsystem, [string]$Output, [string[]]$Inputs, [string[]]$Libraries, [switch]$NoLtcG) {
    $linkArgs = @('/nologo')
    if (-not $NoLtcG) { $linkArgs += '/LTCG' }
    $linkArgs += @(
        '/OPT:REF', '/OPT:ICF', "/SUBSYSTEM:$Subsystem", '/MACHINE:X64',
        "/LIBPATH:$($msvc.Lib)",
        "/LIBPATH:$(Join-Path $sdk.Lib 'um\x64')",
        "/LIBPATH:$(Join-Path $sdk.Lib 'ucrt\x64')"
    )
    $linkArgs += $Libraries
    $linkArgs += "/OUT:$Output"
    $linkArgs += $Inputs
    Write-Host "[BUILD] Linking $(Split-Path -Leaf $Output)..."
    Invoke-Native $msvc.Link $linkArgs
}

$packageVersion = Read-PackageVersion $manifestPath
if (-not $packageVersion) { Fail 'Package version is empty in Nirqoba.toml.' }

$channel = 'stable'
if ($packageVersion -match '-beta$') {
    $channel = 'beta'
} elseif ($packageVersion -match '-rc$') {
    $channel = 'rc'
}
$outDir = Join-Path $installerRoot "dist\$channel"
$packageDir = Join-Path $outDir 'package'
$payloadBin = Join-Path $outDir 'payload.bin'

Write-Host "[BUILD] Altair installer $packageVersion ($channel channel)"
Write-Host "[BUILD] Output directory: $outDir"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
Get-ChildItem -LiteralPath $outDir -File -Include '*.obj', '*.res' -ErrorAction SilentlyContinue |
    Remove-Item -Force

foreach ($asset in @('altair_installer.ico', 'Altair logo.png')) {
    if (-not (Test-Path -LiteralPath (Join-Path $assetsDir $asset) -PathType Leaf)) {
        Fail "Required asset not found: $(Join-Path $assetsDir $asset)"
    }
}
$pythonCmd = Get-Command python -ErrorAction SilentlyContinue
if (-not $pythonCmd) {
    Fail 'Python was not found on PATH (required to pack the installer payload).'
}
$msvc = Find-Msvc
$sdk = Find-WindowsSdk

Write-Host '[BUILD] [1/7] Generating installer version header...'
& (Join-Path $PSScriptRoot 'generate_version_header.ps1') -ManifestFile $manifestPath -OutFile (Join-Path $outDir 'installer_version_generated.h')

Write-Host "[BUILD] [2/7] Staging Altair $packageVersion package..."
& (Join-Path $PSScriptRoot 'stage_package.ps1') -RepoRoot $repoRoot -AltairExe $AltairExe -StageDir $packageDir

Write-Host '[BUILD] [3/7] Compiling and linking uninstaller (uninstall.exe)...'
Compile-Resource (Join-Path $srcDir 'uninstall.rc') (Join-Path $outDir 'uninstall.res') 'uninstaller'
Compile-Object (Join-Path $srcDir 'uninstall_main.cpp') (Join-Path $outDir 'uninstall.obj') 'uninstaller' -NoLtcG
Link-Binary 'WINDOWS' (Join-Path $packageDir 'uninstall.exe') @(
    (Join-Path $outDir 'uninstall.obj'), (Join-Path $outDir 'uninstall.res')
) @(
    'user32.lib', 'gdi32.lib', 'kernel32.lib', 'shell32.lib', 'shlwapi.lib',
    'advapi32.lib', 'd2d1.lib', 'dwrite.lib', 'windowscodecs.lib', 'dwmapi.lib',
    'ole32.lib', 'uxtheme.lib'
) -NoLtcG

Write-Host '[BUILD] [4/7] Packing payload package (NRQB)...'
Invoke-Native $pythonCmd.Source @(
    (Join-Path $PSScriptRoot 'pack_payload.py'), $packageDir, $payloadBin
)
if (-not (Test-Path -LiteralPath $payloadBin -PathType Leaf)) {
    Fail "Payload archive was not created: $payloadBin"
}

Write-Host '[BUILD] [5/7] Compiling installer resources...'
Compile-Resource (Join-Path $srcDir 'installer.rc') (Join-Path $outDir 'installer.res') 'GUI installer'
Compile-Resource (Join-Path $srcDir 'installer_cli.rc') (Join-Path $outDir 'installer_cli.res') 'CLI installer'

Write-Host '[BUILD] [6/7] Compiling and linking AltairSetup_x86_64.exe (GUI)...'
Compile-Object (Join-Path $srcDir 'installer_main.cpp') (Join-Path $outDir 'installer.obj') 'GUI installer'
$guiName = 'AltairSetup_x86_64.exe'
$guiPath = Join-Path $outDir $guiName
Link-Binary 'WINDOWS' $guiPath @(
    (Join-Path $outDir 'installer.obj'), (Join-Path $outDir 'installer.res')
) @(
    'user32.lib', 'gdi32.lib', 'kernel32.lib', 'shell32.lib', 'shlwapi.lib',
    'advapi32.lib', 'd2d1.lib', 'dwrite.lib', 'windowscodecs.lib', 'dwmapi.lib',
    'ole32.lib', 'comctl32.lib', 'comdlg32.lib', 'uxtheme.lib'
)

Write-Host '[BUILD] [7/7] Compiling and linking AltairSetupCLI_x86_64.exe (CLI)...'
Compile-Object (Join-Path $srcDir 'installer_cli_main.cpp') (Join-Path $outDir 'installer_cli.obj') 'CLI installer'
$cliName = 'AltairSetupCLI_x86_64.exe'
$cliPath = Join-Path $outDir $cliName
Link-Binary 'CONSOLE' $cliPath @(
    (Join-Path $outDir 'installer_cli.obj'), (Join-Path $outDir 'installer_cli.res')
) @(
    'user32.lib', 'advapi32.lib', 'shell32.lib', 'kernel32.lib'
)

Write-Host ''
Write-Host '============================================================'
Write-Host '  Build Successful!'
Write-Host "  Version:   $packageVersion"
Write-Host "  Channel:   $channel"
Write-Host "  GUI:       $guiPath ($((Get-Item -LiteralPath $guiPath).Length) bytes)"
Write-Host "  CLI:       $cliPath ($((Get-Item -LiteralPath $cliPath).Length) bytes)"
Write-Host '============================================================'
