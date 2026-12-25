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

function Assert-Case {
    param(
        [string]$Name,
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [int]$ExpectedExit,
        [string]$WorkingDirectory = $repoRoot,
        [AllowEmptyCollection()][string[]]$StdoutContains = @(),
        [AllowEmptyCollection()][string[]]$StderrContains = @(),
        [AllowEmptyCollection()][string[]]$StdoutNotContains = @(),
        [bool]$ExpectStdoutEmpty = $false,
        [bool]$ExpectStderrEmpty = $false,
        [string]$ExpectedStdoutTrimmed = $null,
        [scriptblock]$Verify = $null
    )

    $result = Invoke-Altair -Arguments $Arguments -WorkingDirectory $WorkingDirectory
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
    foreach ($needle in $StdoutNotContains) {
        if ($result.Stdout.Contains($needle)) {
            $problems += "stdout unexpectedly contains '$needle'"
        }
    }
    if ($null -ne $Verify) {
        $verifyResult = & $Verify $result
        if ($null -ne $verifyResult) {
            foreach ($item in @($verifyResult)) {
                if ($null -ne $item -and "$item" -ne "") {
                    $problems += "$item"
                }
            }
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
        "  plan    Inspect the build plan",
        "  run     Build and run",
        "  clean   Remove",
        "Options:",
        "-h, --help",
        "-V, --version",
        "Run 'altair <command> --help'"
    ) `
    -StdoutNotContains @("(not implemented yet)")

Assert-Case -Name "help short flag prints full help to stdout" `
    -Arguments @("-h") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @("Usage:", "Commands:")

Assert-Case -Name "version long flag prints version to stdout" `
    -Arguments @("--version") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -ExpectedStdoutTrimmed "altair 0.1.32-beta"

Assert-Case -Name "version short flag prints version to stdout" `
    -Arguments @("-V") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -ExpectedStdoutTrimmed "altair 0.1.32-beta"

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

Assert-Case -Name "build command help prints usage and implemented status" `
    -Arguments @("build", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "build - Build a project or workspace.",
        "Usage:",
        "altair build [--target <name>] [--profile <name>] [--clean] [--dry-run]",
        "Status:",
        "implemented",
        "-h, --help"
    )

Assert-Case -Name "run command help prints usage and implemented status" `
    -Arguments @("run", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "run - Build and run a project target.",
        "Usage:",
        "altair run [--target <name>] [--profile <name>] [-- <args...>]",
        "Status:",
        "implemented",
        "-h, --help"
    )

Assert-Case -Name "missing option value reports CLI005 on stderr" `
    -Arguments @("build", "--target") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI005]: option '--target' requires a value")

Assert-Case -Name "plan command help prints usage and implemented status" `
    -Arguments @("plan", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "plan - Inspect the build plan without executing tasks.",
        "Usage:",
        "altair plan [--target <name>] [--profile <name>]",
        "implemented"
    )

Assert-Case -Name "new command help prints usage and implemented status" `
    -Arguments @("new", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "new - Create a new project in a new directory.",
        "Usage:",
        "altair new [--name <name>] <directory>",
        "implemented"
    )

Assert-Case -Name "init command help prints usage and implemented status" `
    -Arguments @("init", "--help") -ExpectedExit 0 -ExpectStderrEmpty $true `
    -StdoutContains @(
        "init - Initialize an Altair project in an existing directory.",
        "Usage:",
        "altair init [--name <name>] [directory]",
        "implemented"
    )

Assert-Case -Name "bare new reports the missing directory as CLI007" `
    -Arguments @("new") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI007]: command 'new' requires a directory argument")

Assert-Case -Name "new without a directory name reports CLI007" `
    -Arguments @("new", "--name", "demo") -ExpectedExit 2 -ExpectStdoutEmpty $true `
    -StderrContains @("error[CLI007]: command 'new' requires a directory argument")

function Write-FixtureText {
    param([string]$Path, [string]$Text)
    $utf8NoBom = New-Object System.Text.UTF8Encoding -ArgumentList $false
    $parent = Split-Path -Parent $Path
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    [System.IO.File]::WriteAllText($Path, $Text, $utf8NoBom)
}

$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("altair-smoke-" + [Guid]::NewGuid().ToString("N"))
$projectDir = Join-Path $tempRoot "project"
$manifestPath = Join-Path $projectDir "build.altair"
$mainSourcePath = Join-Path $projectDir "src\main.nrqba"
$artifactPath = Join-Path $projectDir "out\cli-smoke.exe"
$outputDir = Join-Path $projectDir "out"
$statePath = Join-Path $projectDir ".altair\build-state.txt"

$validManifest = @"
project {
  name = "cli-smoke"
  version = "0.1.0"
  sources {
    include = ["src/**/*.nrqba"]
  }
  output {
    kind = executable
    directory = "out"
  }
}
"@

$validSource = @"
import env;
import io;
import list;
import string;
int function main() {
    write_stdout("fixture stdout\n");
    write_stderr("fixture stderr\n");
    var List<string_owned> args = args();
    var int i = 0;
    while (i < list_len<string_owned>(&args)) {
        let string arg = at(&args, i);
        write_stdout("arg:" + arg + "\n");
        i += 1;
    }
    return 0;
}
"@

try {
    Write-FixtureText -Path $manifestPath -Text $validManifest
    Write-FixtureText -Path $mainSourcePath -Text $validSource

    Assert-Case -Name "plan prints the build plan without producing outputs" `
        -Arguments @("plan") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "altair plan - inspection only",
            "project: cli-smoke",
            "target: cli-smoke",
            "profile: none",
            "compile:nirqoba",
            "planning only: no tasks were executed"
        ) `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath $outputDir) {
                return "plan created the output directory"
            }
            if (Test-Path -LiteralPath $statePath) {
                return "plan wrote build state"
            }
            return $null
        }

    Assert-Case -Name "plan --profile debug reports the selected profile" `
        -Arguments @("plan", "--profile", "debug") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @("profile: debug", "planning only: no tasks were executed")

    Assert-Case -Name "plan rejects --dry-run with CLI004" `
        -Arguments @("plan", "--dry-run") -WorkingDirectory $projectDir `
        -ExpectedExit 2 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI004]: unexpected argument '--dry-run'")

    $scaffoldRoot = Join-Path $tempRoot "scaffold checks"
    New-Item -ItemType Directory -Path $scaffoldRoot -Force | Out-Null
    $newProjectDir = Join-Path $scaffoldRoot "My First App"

    Assert-Case -Name "new scaffolds a project in a new directory with spaces" `
        -Arguments @("new", $newProjectDir) -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @("created project 'my-first-app'") `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath (Join-Path $newProjectDir "build.altair"))) {
                return "new did not write build.altair"
            }
            if (-not (Test-Path -LiteralPath (Join-Path $newProjectDir "src\main.nrqba"))) {
                return "new did not write src/main.nrqba"
            }
            return $null
        }

    Assert-Case -Name "plan works in the directory created by new" `
        -Arguments @("plan", "--profile", "debug") -WorkingDirectory $newProjectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @("project: my-first-app", "profile: debug") `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath (Join-Path $newProjectDir "build")) {
                return "plan created the build directory"
            }
            return $null
        }

    Assert-Case -Name "init refuses to overwrite an existing scaffolded project" `
        -Arguments @("init") -WorkingDirectory $newProjectDir `
        -ExpectedExit 1 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI008]", "refusing to overwrite existing path")

    $initDir = Join-Path $scaffoldRoot "existing project"
    New-Item -ItemType Directory -Path $initDir -Force | Out-Null

    Assert-Case -Name "init scaffolds a project in an existing directory" `
        -Arguments @("init", "--name", "init-demo") -WorkingDirectory $initDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @("initialized project 'init-demo'") `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath (Join-Path $initDir "build.altair"))) {
                return "init did not write build.altair"
            }
            if (-not (Test-Path -LiteralPath (Join-Path $initDir "src\main.nrqba"))) {
                return "init did not write src/main.nrqba"
            }
            return $null
        }

    Assert-Case -Name "init rejects a nonexistent directory without creating it" `
        -Arguments @("init", "--name", "Bad Name", (Join-Path $scaffoldRoot "never-created")) `
        -ExpectedExit 1 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI008]", "does not exist") `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath (Join-Path $scaffoldRoot "never-created")) {
                return "init created a directory that did not exist"
            }
            return $null
        }

    Assert-Case -Name "build --dry-run prints a plan without producing outputs" `
        -Arguments @("build", "--dry-run") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "altair plan - inspection only",
            "project: cli-smoke",
            "target: cli-smoke",
            "compile:nirqoba",
            "execution: executable",
            "planning only: no tasks were executed"
        ) `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath $outputDir) {
                return "dry run created the output directory"
            }
            return $null
        }

    Assert-Case -Name "build compiles and verifies a real Nirqoba project" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "task discovery:sources: succeeded",
            "task compile:nirqoba: succeeded",
            "task link: succeeded",
            "task target:cli-smoke: succeeded",
            "incremental summary: executed 4, up-to-date 0, skipped 0, compiler launches 1",
            "build succeeded"
        ) `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath $artifactPath)) {
                return "artifact was not produced at $artifactPath"
            }
            if (-not (Test-Path -LiteralPath $statePath)) {
                return "incremental build state was not written at $statePath"
            }
            return $null
        }

    Assert-Case -Name "unchanged rebuild skips every verified task" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "task discovery:sources: up-to-date",
            "task compile:nirqoba: up-to-date",
            "task link: up-to-date",
            "task target:cli-smoke: up-to-date",
            "incremental summary: executed 0, up-to-date 4, skipped 0, compiler launches 0",
            "build succeeded"
        ) `
        -StdoutNotContains @("(rebuild reason:") `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath $artifactPath)) {
                return "unchanged rebuild removed the artifact"
            }
            return $null
        }

    Write-FixtureText -Path $mainSourcePath -Text ($validSource + "`n// incremental change`n")

    Assert-Case -Name "changed source rebuilds dependents and reports a reason" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "task discovery:sources: up-to-date",
            "task compile:nirqoba: succeeded",
            "(rebuild reason: fingerprint changed)",
            "incremental summary: executed 3, up-to-date 1, skipped 0, compiler launches 1",
            "build succeeded"
        )

    Assert-Case -Name "build --clean ignores prior state and rebuilds every task" `
        -Arguments @("build", "--clean") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "task discovery:sources: succeeded",
            "(rebuild reason: clean build requested)",
            "incremental summary: executed 4, up-to-date 0, skipped 0, compiler launches 1",
            "build succeeded"
        )

    Remove-Item -LiteralPath $artifactPath -Force

    Assert-Case -Name "missing artifact triggers a rebuild before reuse" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "(rebuild reason: output artifact is missing or invalid)",
            "compiler launches 1",
            "build succeeded"
        ) `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath $artifactPath)) {
                return "missing artifact was not restored"
            }
            return $null
        }

    Write-FixtureText -Path $statePath -Text "not a valid build state`n"

    Assert-Case -Name "malformed build state is replaced by a fresh rebuild" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "(rebuild reason: build state is malformed)",
            "incremental summary: executed 4, up-to-date 0, skipped 0, compiler launches 1",
            "build succeeded"
        ) `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath $statePath)) {
                return "malformed state was not replaced"
            }
            $stateText = [System.IO.File]::ReadAllText($statePath)
            if (-not $stateText.StartsWith("altair-build-state 1")) {
                return "replacement state lacks the version header"
            }
            return $null
        }

    Assert-Case -Name "run rejects --clean with CLI004" `
        -Arguments @("run", "--clean") -WorkingDirectory $projectDir `
        -ExpectedExit 2 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI004]")

    Assert-Case -Name "clean rejects --clean with CLI004" `
        -Arguments @("clean", "--clean") -WorkingDirectory $projectDir `
        -ExpectedExit 2 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI004]")

    Assert-Case -Name "run passes program arguments verbatim and forwards streams" `
        -Arguments @("run", "--", "one", "two", "--help") -WorkingDirectory $projectDir `
        -ExpectedExit 0 `
        -StdoutContains @(
            "fixture stdout",
            "arg:one",
            "arg:two",
            "arg:--help"
        ) `
        -StderrContains @("fixture stderr") `
        -StdoutNotContains @("build succeeded")

    Write-FixtureText -Path $mainSourcePath -Text @"
int function main() {
    return missing_symbol;
}
"@

    Assert-Case -Name "build failure reports diagnostics and removes the stale artifact" `
        -Arguments @("build") -WorkingDirectory $projectDir `
        -ExpectedExit 1 `
        -StdoutContains @("task compile:nirqoba: failed", "build failed") `
        -StderrContains @("error[", "error[EXEC007]") `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath $artifactPath) {
                return "stale artifact remained after a failed build"
            }
            return $null
        }

    Write-FixtureText -Path $mainSourcePath -Text ($validSource -replace "return 0;", "return 7;")

    Assert-Case -Name "run propagates a non-zero program exit code" `
        -Arguments @("run") -WorkingDirectory $projectDir `
        -ExpectedExit 7 `
        -StdoutContains @("fixture stdout") `
        -StderrContains @("fixture stderr", "error[EXEC009]", "program failed with exit code 7")

    $stateDir = Join-Path $projectDir ".altair"
    $keepStatePath = Join-Path $stateDir "keep.txt"
    $keepProjectPath = Join-Path $projectDir "notes.txt"
    Write-FixtureText -Path $keepStatePath -Text "unrelated state data`n"
    Write-FixtureText -Path $keepProjectPath -Text "unrelated project data`n"

    Assert-Case -Name "clean removes output and state while preserving unrelated data" `
        -Arguments @("clean") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @(
            "removed output directory",
            "removed build state"
        ) `
        -Verify {
            param($result)
            if (Test-Path -LiteralPath $outputDir) {
                return "clean left the output directory in place"
            }
            if (Test-Path -LiteralPath $statePath) {
                return "clean left the build state file in place"
            }
            if (-not (Test-Path -LiteralPath $mainSourcePath)) {
                return "clean removed a project source file"
            }
            if (-not (Test-Path -LiteralPath $keepStatePath)) {
                return "clean removed an unrelated file inside .altair"
            }
            if (-not (Test-Path -LiteralPath $keepProjectPath)) {
                return "clean removed an unrelated project file"
            }
            return $null
        }

    Assert-Case -Name "clean of a missing output directory is a successful no-op" `
        -Arguments @("clean") -WorkingDirectory $projectDir `
        -ExpectedExit 0 -ExpectStderrEmpty $true `
        -StdoutContains @("nothing to clean", "does not exist") `
        -StdoutNotContains @("removed build state")

    $emptyDir = Join-Path $tempRoot "empty"
    New-Item -ItemType Directory -Path $emptyDir -Force | Out-Null
    Assert-Case -Name "build outside a project reports CLI006 on stderr" `
        -Arguments @("build") -WorkingDirectory $emptyDir `
        -ExpectedExit 1 -ExpectStdoutEmpty $true `
        -StderrContains @("error[CLI006]: project discovery failed", "hint:")

    $invalidDir = Join-Path $tempRoot "invalid"
    Write-FixtureText -Path (Join-Path $invalidDir "build.altair") -Text "project {`n  name = `n}`n"
    Assert-Case -Name "build with an invalid manifest reports diagnostics" `
        -Arguments @("build") -WorkingDirectory $invalidDir `
        -ExpectedExit 1 -ExpectStdoutEmpty $true `
        -StderrContains @("error[")

    $unsafeDir = Join-Path $tempRoot "unsafe"
    Write-FixtureText -Path (Join-Path $unsafeDir "build.altair") -Text @"
project {
  name = "unsafe-smoke"
  version = "0.1.0"
  sources {
    include = ["src/**/*.nrqba"]
  }
  output {
    kind = executable
    directory = "."
  }
}
"@
    Write-FixtureText -Path (Join-Path $unsafeDir "src\main.nrqba") -Text $validSource
    Assert-Case -Name "clean refuses to remove the project root" `
        -Arguments @("clean") -WorkingDirectory $unsafeDir `
        -ExpectedExit 1 -ExpectStdoutEmpty $true `
        -StderrContains @("refusing to clean unsafe output directory") `
        -Verify {
            param($result)
            if (-not (Test-Path -LiteralPath (Join-Path $unsafeDir "build.altair"))) {
                return "unsafe clean removed project files"
            }
            return $null
        }
}
finally {
    if (Test-Path -LiteralPath $tempRoot) {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ""
if ($script:Failures -eq 0) {
    Write-Host "smoke: all $($script:Passes) checks passed"
    exit 0
}
Write-Host "smoke: $($script:Failures) of $($script:Passes + $script:Failures) checks failed"
exit 1
