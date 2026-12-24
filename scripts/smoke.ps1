#requires -Version 5.1
<#
.SYNOPSIS
    End-to-end smoke tests for the compiled Altair CLI.

.DESCRIPTION
    Builds altair.exe with the Nirqoba compiler and exercises the real
    executable: stdout, stderr, and exit codes for the initial CLI surface.
    This is the executable-level companion to `nirqoba test`, which covers
    the in-process modules.

    This script is intentionally Windows/PowerShell only so it can exercise the
    compiled executable independently of the in-process test runner. The
    Nirqoba 1.1 standard library now provides a portable `process` module; new
    executable-level tests should use the Altair command boundary instead of
    adding more PowerShell harness logic.
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

$repoRoot = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $repoRoot "altair.exe"

$script:Passes = 0
$script:Failures = 0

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
    param([AllowEmptyCollection()][string[]]$Arguments = @())

    $startInfo = New-Object System.Diagnostics.ProcessStartInfo
    $startInfo.FileName = $exePath
    $startInfo.Arguments = ConvertTo-CommandLine $Arguments
    $startInfo.WorkingDirectory = $repoRoot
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

function Assert-Case {
    param(
        [string]$Name,
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [int]$ExpectedExit,
        [AllowEmptyCollection()][string[]]$StdoutContains = @(),
        [AllowEmptyCollection()][string[]]$StderrContains = @(),
        [bool]$ExpectStdoutEmpty = $false,
        [bool]$ExpectStderrEmpty = $false,
        [string]$ExpectedStdoutTrimmed = $null
    )

    $result = Invoke-Altair -Arguments $Arguments
    $problems = @()

    if ($result.ExitCode -ne $ExpectedExit) {
        $problems += "expected exit code $ExpectedExit, got $($result.ExitCode)"
    }
    if ($ExpectStdoutEmpty -and $result.Stdout -ne "") {
        $problems += "expected empty stdout, got: $($result.Stdout)"
    }
    if ($ExpectStderrEmpty -and $result.Stderr -ne "") {
        $problems += "expected empty stderr, got: $($result.Stderr)"
    }
    if ($PSBoundParameters.ContainsKey("ExpectedStdoutTrimmed") -and $result.Stdout.Trim() -ne $ExpectedStdoutTrimmed) {
        $problems += "expected stdout '$ExpectedStdoutTrimmed', got '$($result.Stdout.Trim())'"
    }
    foreach ($needle in $StdoutContains) {
        if (-not $result.Stdout.Contains($needle)) {
            $problems += "stdout missing '$needle'"
        }
    }
    foreach ($needle in $StderrContains) {
        if (-not $result.Stderr.Contains($needle)) {
            $problems += "stderr missing '$needle'"
        }
    }

    if ($problems.Count -eq 0) {
        $script:Passes += 1
        Write-Host "  ok   $Name"
    }
    else {
        $script:Failures += 1
        Write-Host "  FAIL $Name"
        foreach ($problem in $problems) {
            Write-Host "         $problem"
        }
    }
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
    Write-Host "smoke: nirqoba build failed (exit $buildExit)"
    exit 1
}
if (-not (Test-Path -LiteralPath $exePath)) {
    Write-Host "smoke: built executable not found at $exePath"
    exit 1
}

Write-Host "Running CLI smoke tests against $exePath"

Assert-Case -Name "help long flag prints full help to stdout" `
    -Arguments @("--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "altair - A unified build system",
        "Usage:",
        "altair <command> [options]",
        "Commands:",
        "  init    Initialize",
        "  new     Create",
        "  build   Build",
        "  clean   Remove",
        "(not implemented yet)",
        "Options:",
        "-h, --help",
        "-V, --version",
        "Run 'altair <command> --help'"
    )

Assert-Case -Name "help short flag prints full help to stdout" `
    -Arguments @("-h") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @("Usage:", "Commands:")

Assert-Case -Name "version long flag prints version to stdout" `
    -Arguments @("--version") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -ExpectedStdoutTrimmed "altair 0.1.18-beta"

Assert-Case -Name "version short flag prints version to stdout" `
    -Arguments @("-V") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -ExpectedStdoutTrimmed "altair 0.1.18-beta"

Assert-Case -Name "no arguments reports missing command on stderr" `
    -Arguments @() -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI003]: no command was given", "hint: Run 'altair --help' to see available commands.")

Assert-Case -Name "unknown command reports CLI001 on stderr" `
    -Arguments @("frobnicate") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI001]: unknown command 'frobnicate'", "hint: Run 'altair --help' to see available commands.")

Assert-Case -Name "unknown option reports CLI002 on stderr" `
    -Arguments @("--bogus") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI002]: unknown option '--bogus'")

Assert-Case -Name "unexpected command argument reports CLI004 on stderr" `
    -Arguments @("build", "extra") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI004]: unexpected argument 'extra'")

Assert-Case -Name "global help rejects trailing argument" `
    -Arguments @("--help", "extra") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI004]: unexpected argument 'extra'")

Assert-Case -Name "command help prints usage and status to stdout" `
    -Arguments @("build", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "build - Build a project or workspace.",
        "Usage:",
        "altair build",
        "Status:",
        "not implemented yet",
        "-h, --help"
    )

foreach ($command in @("init", "new", "build", "clean")) {
    Assert-Case -Name "command '$command' reports not implemented on stderr" `
        -Arguments @($command) -ExpectedExit 3 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI010]: command '$command' is not implemented yet")
}

Write-Host ""
if ($script:Failures -eq 0) {
    Write-Host "smoke: all $($script:Passes) checks passed"
    exit 0
}
Write-Host "smoke: $($script:Failures) of $($script:Passes + $script:Failures) checks failed"
exit 1
