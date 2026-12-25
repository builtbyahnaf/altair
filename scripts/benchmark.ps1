#requires -Version 5.1
<#
.SYNOPSIS
    Benchmarks Altair's incremental build work and elapsed time.

.DESCRIPTION
    Builds altair.exe, creates a small real multi-module Nirqoba project in a
    temporary directory, and measures the required scenarios:

      * initial build (default configuration)
      * unchanged rebuild (default configuration)
      * initial Debug profile build
      * unchanged Debug profile rebuild
      * initial Release profile build
      * unchanged Release profile rebuild
      * single-file change (Release profile)
      * multi-dependent change (Release profile)
      * clean rebuild (`altair clean` followed by `altair build --profile release`)

    It also measures `build --clean --profile release` as a single-invocation
    clean rebuild. For every scenario it parses the incremental summary
    (executed, up-to-date, skipped, compiler launches), records elapsed
    wall-clock time, and runs the resulting executable to confirm its output
    is correct.

    The fixture declares debug and release profiles and has two imported
    modules (alpha and beta). A single-file change edits alpha; a
    multi-dependent change edits alpha, beta, and main. The numbers are
    single-run measurements on the current machine and are intended for
    regression comparison rather than statistical benchmarking.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $repoRoot "altair.exe"

function ConvertTo-CommandLine {
    param([string[]]$Arguments)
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
    return ($parts -join ' ')
}

function Invoke-Altair {
    param(
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [string]$WorkingDirectory = $repoRoot
    )

    $startInfo = New-Object System.Diagnostics.ProcessStartInfo
    $startInfo.FileName = $exePath
    $startInfo.Arguments = ConvertTo-CommandLine $Arguments
    $startInfo.WorkingDirectory = $WorkingDirectory
    $startInfo.UseShellExecute = $false
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    $startInfo.CreateNoWindow = $true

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

function Invoke-Measured {
    param(
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [string]$WorkingDirectory
    )
    $stopwatch = [System.Diagnostics.Stopwatch]::StartNew()
    $result = Invoke-Altair -Arguments $Arguments -WorkingDirectory $WorkingDirectory
    $stopwatch.Stop()
    return [pscustomobject]@{
        Result    = $result
        ElapsedMs = $stopwatch.Elapsed.TotalMilliseconds
    }
}

function Write-FixtureText {
    param([string]$Path, [string]$Text)
    $utf8NoBom = New-Object System.Text.UTF8Encoding -ArgumentList $false
    $parent = Split-Path -Parent $Path
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    [System.IO.File]::WriteAllText($Path, $Text, $utf8NoBom)
}

function Get-ProgramOutput {
    param([string]$Path, [string]$WorkingDirectory)
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Path
    $psi.WorkingDirectory = $WorkingDirectory
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true

    $process = New-Object System.Diagnostics.Process
    $process.StartInfo = $psi
    [void]$process.Start()
    $stdout = $process.StandardOutput.ReadToEnd()
    $stderr = $process.StandardError.ReadToEnd()
    $process.WaitForExit()
    if ($process.ExitCode -ne 0) {
        throw "fixture executable exited with $($process.ExitCode): $stderr"
    }
    return $stdout.Trim()
}

Push-Location $repoRoot
try {
    Write-Host "Building altair.exe with nirqoba..."
    & nirqoba build
    $buildExit = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($buildExit -ne 0) {
    Write-Host "benchmark: nirqoba build failed (exit $buildExit)"
    exit 1
}
if (-not (Test-Path -LiteralPath $exePath)) {
    Write-Host "benchmark: built executable not found at $exePath"
    exit 1
}

$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("altair-benchmark-" + [Guid]::NewGuid().ToString("N"))
$projectDir = Join-Path $tempRoot "project"
$manifestPath = Join-Path $projectDir "build.altair"
$srcDir = Join-Path $projectDir "src"
$mainPath = Join-Path $srcDir "main.nrqba"
$alphaPath = Join-Path $srcDir "alpha.nrqba"
$betaPath = Join-Path $srcDir "beta.nrqba"
$artifactPath = Join-Path $projectDir "out\bench-fixture.exe"

$manifestText = @"
project {
  name = "bench-fixture"
  version = "0.1.0"
  sources {
    include = ["src/**/*.nrqba"]
  }
  profiles {
    debug {
      optimization = none
      debug_info = true
    }
    release {
      optimization = speed
      debug_info = false
    }
  }
  output {
    kind = executable
    directory = "out"
  }
}
"@

function Get-MainSource {
    param([int]$Alpha, [int]$Beta, [string]$Note)
    $text = @"
import io;
import string;
import "alpha";
import "beta";
int function main() {
    let int total = alpha_value() + beta_value();
    write_stdout("total:" + string.from_int(total) + "\n");
    return 0;
}
"@
    if ($Note -ne "") {
        $text = $text + "// $Note`n"
    }
    return $text
}

function Get-ModuleSource {
    param([string]$ModuleName, [string]$FunctionName, [int]$Value)
    return @"
module $ModuleName;
public int function $FunctionName() {
    return $Value;
}
"@
}

$script:Rows = @()

function Record-Scenario {
    param(
        [string]$Name,
        $Measured,
        [string]$ExpectedOutput
    )
    $result = $Measured.Result
    $match = [regex]::Match(
        $result.Stdout,
        'incremental summary: executed (\d+), up-to-date (\d+), skipped (\d+), compiler launches (\d+)')
    if ($result.ExitCode -ne 0 -or -not $match.Success) {
        Write-Host "benchmark: scenario '$Name' failed (exit $($result.ExitCode))"
        Write-Host $result.Stdout
        Write-Host $result.Stderr
        return $false
    }
    $output = Get-ProgramOutput -Path $artifactPath -WorkingDirectory $projectDir
    if ($output -ne $ExpectedOutput) {
        Write-Host "benchmark: scenario '$Name' produced '$output', expected '$ExpectedOutput'"
        return $false
    }
    $script:Rows += [pscustomobject]@{
        Scenario         = $Name
        ElapsedMs        = [Math]::Round($Measured.ElapsedMs, 1)
        Executed         = [int]$match.Groups[1].Value
        UpToDate         = [int]$match.Groups[2].Value
        Skipped          = [int]$match.Groups[3].Value
        CompilerLaunches = [int]$match.Groups[4].Value
        OutputCorrect    = "yes"
    }
    return $true
}

$failed = $false
try {
    Write-FixtureText -Path $manifestPath -Text $manifestText
    Write-FixtureText -Path $alphaPath -Text (Get-ModuleSource "alpha" "alpha_value" 1)
    Write-FixtureText -Path $betaPath -Text (Get-ModuleSource "beta" "beta_value" 2)
    Write-FixtureText -Path $mainPath -Text (Get-MainSource 1 2 "")

    $initial = Invoke-Measured -Arguments @("build") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "initial build" $initial "total:3")) { $failed = $true }

    $unchanged = Invoke-Measured -Arguments @("build") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "unchanged rebuild" $unchanged "total:3")) { $failed = $true }

    $debugInitial = Invoke-Measured -Arguments @("build", "--profile", "debug") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "initial Debug build" $debugInitial "total:3")) { $failed = $true }

    $debugUnchanged = Invoke-Measured -Arguments @("build", "--profile", "debug") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "unchanged Debug rebuild" $debugUnchanged "total:3")) { $failed = $true }

    $releaseInitial = Invoke-Measured -Arguments @("build", "--profile", "release") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "initial Release build" $releaseInitial "total:3")) { $failed = $true }

    $releaseUnchanged = Invoke-Measured -Arguments @("build", "--profile", "release") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "unchanged Release rebuild" $releaseUnchanged "total:3")) { $failed = $true }

    Write-FixtureText -Path $alphaPath -Text (Get-ModuleSource "alpha" "alpha_value" 10)
    $single = Invoke-Measured -Arguments @("build", "--profile", "release") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "single-file change" $single "total:12")) { $failed = $true }

    Write-FixtureText -Path $alphaPath -Text (Get-ModuleSource "alpha" "alpha_value" 20)
    Write-FixtureText -Path $betaPath -Text (Get-ModuleSource "beta" "beta_value" 30)
    Write-FixtureText -Path $mainPath -Text (Get-MainSource 20 30 "multi change")
    $multi = Invoke-Measured -Arguments @("build", "--profile", "release") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "multi-dependent change" $multi "total:50")) { $failed = $true }

    $flag = Invoke-Measured -Arguments @("build", "--clean", "--profile", "release") -WorkingDirectory $projectDir
    if (-not (Record-Scenario "clean rebuild (--clean)" $flag "total:50")) { $failed = $true }

    $clean = Invoke-Measured -Arguments @("clean") -WorkingDirectory $projectDir
    if ($clean.Result.ExitCode -ne 0) {
        Write-Host "benchmark: altair clean failed (exit $($clean.Result.ExitCode))"
        Write-Host $clean.Result.Stderr
        $failed = $true
    }
    else {
        $afterClean = Invoke-Measured -Arguments @("build", "--profile", "release") -WorkingDirectory $projectDir
        $combined = [pscustomobject]@{
            Result    = $afterClean.Result
            ElapsedMs = $clean.ElapsedMs + $afterClean.ElapsedMs
        }
        if (-not (Record-Scenario "clean rebuild (clean then build)" $combined "total:50")) { $failed = $true }
    }
}
catch {
    Write-Host "benchmark: unexpected failure: $_"
    $failed = $true
}
finally {
    if (Test-Path -LiteralPath $tempRoot) {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ""
if ($script:Rows.Count -gt 0) {
    $script:Rows | Format-Table -AutoSize | Out-String | Write-Host
}

if ($failed) {
    Write-Host "benchmark: FAILED"
    exit 1
}
Write-Host "benchmark: all scenarios passed"
exit 0
