#requires -Version 5.1
<#
.SYNOPSIS
    Tests the Windows install, verify, PATH, and uninstall workflow in isolation.

.DESCRIPTION
    Exercises scripts\install.ps1, scripts\verify-install.ps1, and
    scripts\uninstall.ps1 against a temporary installation directory whose
    path contains spaces. The real user/system PATH is never modified:
    install/uninstall run with `-NoPath`, and PATH resolution is tested with a
    process-local `$env:Path` prepend that is restored when the script exits.

    The test also verifies that the installed command works from an arbitrary
    working directory, that a scaffolded project builds and runs in Debug and
    Release, and that unrelated files in the install directory survive
    uninstallation.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $repoRoot "altair.exe"

$script:Passes = 0
$script:Failures = 0

function Assert-True {
    param([string]$Name, [bool]$Condition, [string]$Detail = "")
    if ($Condition) {
        $script:Passes += 1
        Write-Host "  ok   $Name"
    }
    else {
        $script:Failures += 1
        Write-Host "  FAIL $Name"
        if ($Detail -ne "") {
            Write-Host "         $Detail"
        }
    }
}

function Invoke-Process {
    param(
        [string]$FilePath,
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [string]$WorkingDirectory = $repoRoot,
        [hashtable]$Environment = $null
    )
    $parts = @()
    foreach ($argument in $Arguments) {
        if ($argument -eq "") {
            $parts += '""'
        }
        elseif ($argument -match '[\s"]') {
            $escaped = $argument -replace '(\\*)"', '$1$1\"'
            $escaped = $escaped -replace '(\\+)$', '$1$1'
            $parts += '"' + $escaped + '"'
        }
        else {
            $parts += $argument
        }
    }
    $startInfo = New-Object System.Diagnostics.ProcessStartInfo
    $startInfo.FileName = $FilePath
    $startInfo.Arguments = ($parts -join ' ')
    $startInfo.WorkingDirectory = $WorkingDirectory
    $startInfo.UseShellExecute = $false
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    $startInfo.CreateNoWindow = $true
    if ($null -ne $Environment) {
        foreach ($key in $Environment.Keys) {
            $startInfo.EnvironmentVariables[$key] = $Environment[$key]
        }
    }
    $process = New-Object System.Diagnostics.Process
    $process.StartInfo = $startInfo
    [void]$process.Start()
    $stdoutTask = $process.StandardOutput.ReadToEndAsync()
    $stderrTask = $process.StandardError.ReadToEndAsync()
    $process.WaitForExit()
    return [pscustomobject]@{
        ExitCode = $process.ExitCode
        Stdout   = $stdoutTask.Result
        Stderr   = $stderrTask.Result
    }
}

if (-not (Test-Path -LiteralPath $exePath)) {
    Write-Host "test-install: altair.exe not built; run scripts\build.ps1 first"
    exit 1
}

$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("altair install check " + [Guid]::NewGuid().ToString("N"))
$installDir = Join-Path $tempRoot "Program Files\Altair"
$workDir = Join-Path $tempRoot "arbitrary working directory"
New-Item -ItemType Directory -Path $workDir -Force | Out-Null

$originalPath = $env:Path
$failed = $false
try {
    Write-Host "Installing into isolated directory: $installDir"
    $install = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "install.ps1"),
        "-InstallDirectory", $installDir,
        "-Source", $exePath,
        "-NoPath"
    )
    Assert-True "install succeeds without touching PATH" ($install.ExitCode -eq 0) ($install.Stdout + $install.Stderr)
    $installedExe = Join-Path $installDir "altair.exe"
    Assert-True "installed executable exists" (Test-Path -LiteralPath $installedExe -PathType Leaf)

    $verify = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "verify-install.ps1"),
        "-InstallDirectory", $installDir
    )
    Assert-True "verify-install passes for the isolated install" ($verify.ExitCode -eq 0) ($verify.Stdout + $verify.Stderr)

    # PATH resolution is process-local: prepend the install dir for child
    # processes and invoke `altair` by name through cmd.exe's PATH lookup.
    $env:Path = "$installDir;$originalPath"
    $resolved = Get-Command altair -ErrorAction SilentlyContinue
    $pathMatches = $false
    if ($null -ne $resolved) {
        $resolvedFull = [System.IO.Path]::GetFullPath($resolved.Source)
        $installedFull = [System.IO.Path]::GetFullPath($installedExe)
        $pathMatches = $resolvedFull.Equals($installedFull, [System.StringComparison]::OrdinalIgnoreCase)
    }
    Assert-True "altair resolves through the process PATH" $pathMatches

    $version = Invoke-Process -FilePath "altair" -Arguments @("--version") -WorkingDirectory $workDir
    Assert-True "installed altair runs from an arbitrary working directory" (
        $version.ExitCode -eq 0 -and $version.Stdout.Trim().StartsWith("altair ")) (
        "exit $($version.ExitCode): $($version.Stdout)$($version.Stderr)")

    $newResult = Invoke-Process -FilePath "altair" -Arguments @("new", "Installed Demo") -WorkingDirectory $workDir
    Assert-True "installed altair scaffolds a project in a path with spaces" (
        $newResult.ExitCode -eq 0 -and $newResult.Stdout.Contains("created project 'installed-demo'")) (
        "exit $($newResult.ExitCode): $($newResult.Stdout)$($newResult.Stderr)")
    $projectDir = Join-Path $workDir "Installed Demo"
    $scaffoldFilesExist = (Test-Path -LiteralPath (Join-Path $projectDir "build.altair")) -and (Test-Path -LiteralPath (Join-Path $projectDir "src\main.nrqba"))
    Assert-True "scaffolded manifest and source exist" $scaffoldFilesExist

    $debugRun = Invoke-Process -FilePath "altair" -Arguments @("run", "--profile", "debug") -WorkingDirectory $projectDir
    Assert-True "installed altair runs a Debug project" (
        $debugRun.ExitCode -eq 0 -and $debugRun.Stdout.Contains("Hello from installed-demo!")) (
        "exit $($debugRun.ExitCode): $($debugRun.Stdout)$($debugRun.Stderr)")

    $releaseRun = Invoke-Process -FilePath "altair" -Arguments @("run", "--profile", "release") -WorkingDirectory $projectDir
    Assert-True "installed altair runs a Release project" (
        $releaseRun.ExitCode -eq 0 -and $releaseRun.Stdout.Contains("Hello from installed-demo!")) (
        "exit $($releaseRun.ExitCode): $($releaseRun.Stdout)$($releaseRun.Stderr)")

    # Unrelated user files in the install directory must survive uninstall.
    $keepFile = Join-Path $installDir "user-notes.txt"
    [System.IO.File]::WriteAllText($keepFile, "keep me`n")
    $uninstall = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "uninstall.ps1"),
        "-InstallDirectory", $installDir,
        "-NoPath"
    )
    Assert-True "uninstall succeeds" ($uninstall.ExitCode -eq 0) ($uninstall.Stdout + $uninstall.Stderr)
    Assert-True "uninstall removed altair.exe" (-not (Test-Path -LiteralPath $installedExe))
    $keepFilePreserved = (Test-Path -LiteralPath $keepFile) -and ((Get-Content -LiteralPath $keepFile -Raw) -eq "keep me`n")
    Assert-True "uninstall preserved unrelated files" $keepFilePreserved
    Assert-True "uninstall kept the non-empty directory" (Test-Path -LiteralPath $installDir)

    Remove-Item -LiteralPath $keepFile -Force
    $uninstallAgain = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "uninstall.ps1"),
        "-InstallDirectory", $installDir,
        "-NoPath"
    )
    Assert-True "repeated uninstall is successful and removes the empty directory" (
        $uninstallAgain.ExitCode -eq 0 -and -not (Test-Path -LiteralPath $installDir)) (
        "exit $($uninstallAgain.ExitCode): $($uninstallAgain.Stdout)$($uninstallAgain.Stderr)")

    # Missing installation: verification reports failure, uninstall is benign.
    $verifyMissing = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "verify-install.ps1"),
        "-InstallDirectory", $installDir
    )
    Assert-True "verify-install fails when nothing is installed" ($verifyMissing.ExitCode -ne 0)
    $uninstallMissing = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "uninstall.ps1"),
        "-InstallDirectory", $installDir,
        "-NoPath"
    )
    Assert-True "uninstall of a missing installation succeeds" ($uninstallMissing.ExitCode -eq 0)
}
catch {
    Write-Host "test-install: unexpected failure: $_"
    $failed = $true
}
finally {
    $env:Path = $originalPath
    if (Test-Path -LiteralPath $tempRoot) {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ""
if ($failed -or $script:Failures -gt 0) {
    Write-Host "test-install: FAILED ($($script:Failures) failed, $($script:Passes) passed)"
    exit 1
}
Write-Host "test-install: all $($script:Passes) checks passed"
exit 0
