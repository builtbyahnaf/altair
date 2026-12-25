#requires -Version 5.1
<#
.SYNOPSIS
    Runs the Release Candidate acceptance suite against real projects.

.DESCRIPTION
    Builds altair.exe and exercises the committed example projects under
    `examples/` in temporary copies (the repository is never polluted with
    build output). The suite covers the required scenarios:

      1. minimal project
      2. multi-file project
      3. library linking (user32 import library)
      4. Debug profile build and run
      5. Release profile build and run
      6. custom compiler options
      7. custom output directory and filename
      8. invalid source (including stale artifact removal)
      9. invalid manifest
     10. missing library
     11. incremental unchanged rebuild and single-file change
     12. project path containing spaces
     13. installed executable resolved through PATH, with Debug and Release
         `altair run`

    Every valid scenario verifies the produced binary and its real stdout.
    Every failure scenario verifies exit status, diagnostics, and that no
    usable stale artifact remains. The installed-executable scenario uses an
    isolated temporary install directory and a process-local PATH; the real
    user/system PATH is never modified.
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
            $detailText = $Detail.Trim()
            if ($detailText.Length -gt 800) {
                $detailText = $detailText.Substring(0, 800) + "..."
            }
            Write-Host "         $detailText"
        }
    }
}

function Get-OutputSummary {
    param($Result)
    return ("exit " + $Result.ExitCode + "`nstdout: " + $Result.Stdout + "`nstderr: " + $Result.Stderr)
}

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

function Invoke-Process {
    param(
        [string]$FilePath,
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [string]$WorkingDirectory = $repoRoot
    )
    $startInfo = New-Object System.Diagnostics.ProcessStartInfo
    $startInfo.FileName = $FilePath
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

function Invoke-Altair {
    param(
        [AllowEmptyCollection()][string[]]$Arguments = @(),
        [string]$WorkingDirectory,
        [string]$Altair = $exePath
    )
    return Invoke-Process -FilePath $Altair -Arguments $Arguments -WorkingDirectory $WorkingDirectory
}

function Get-ProgramOutput {
    param([string]$Path, [string]$WorkingDirectory)
    $result = Invoke-Process -FilePath $Path -Arguments @() -WorkingDirectory $WorkingDirectory
    if ($result.ExitCode -ne 0) {
        throw "fixture executable exited with $($result.ExitCode): $($result.Stderr)"
    }
    return $result.Stdout.Trim()
}

function Copy-Example {
    param([string]$Name, [string]$Destination)
    $source = Join-Path $repoRoot ("examples\" + $Name)
    Copy-Item -LiteralPath $source -Destination $Destination -Recurse -Force
}

function Write-Utf8File {
    param([string]$Path, [string]$Text)
    $parent = Split-Path -Parent $Path
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    [System.IO.File]::WriteAllText($Path, $Text, (New-Object System.Text.UTF8Encoding -ArgumentList $false))
}

function Assert-BuildAndRun {
    param(
        [string]$Label,
        [string]$ProjectDir,
        [string]$ArtifactPath,
        [string]$ExpectedOutput,
        [AllowEmptyCollection()][string[]]$BuildArguments = @()
    )
    $build = Invoke-Altair -Arguments (@("build") + $BuildArguments) -WorkingDirectory $ProjectDir
    Assert-True "$Label builds successfully" ($build.ExitCode -eq 0 -and $build.Stderr -eq "") (Get-OutputSummary $build)
    Assert-True "$Label produces the expected executable" (Test-Path -LiteralPath $ArtifactPath -PathType Leaf)
    if (Test-Path -LiteralPath $ArtifactPath -PathType Leaf) {
        $output = Get-ProgramOutput -Path $ArtifactPath -WorkingDirectory $ProjectDir
        Assert-True "$Label executable prints expected output" ($output -eq $ExpectedOutput) ("expected '$ExpectedOutput', got '$output'")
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
if ($buildExit -ne 0 -or -not (Test-Path -LiteralPath $exePath)) {
    Write-Host "acceptance: nirqoba build failed (exit $buildExit)"
    exit 1
}

$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("altair acceptance " + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $tempRoot -Force | Out-Null
$originalPath = $env:Path
$failed = $false
$scenarioCount = 0

function Start-Scenario {
    param([string]$Name)
    $script:scenarioCount += 1
    Write-Host ""
    Write-Host ("[{0}] {1}" -f $script:scenarioCount, $Name)
}

try {
    # 1. Minimal project.
    Start-Scenario "minimal project"
    $minimalDir = Join-Path $tempRoot "minimal"
    Copy-Example -Name "minimal" -Destination $minimalDir
    Assert-BuildAndRun -Label "minimal" -ProjectDir $minimalDir `
        -ArtifactPath (Join-Path $minimalDir "build\example-minimal.exe") `
        -ExpectedOutput "minimal: hello"
    $minimalRun = Invoke-Altair -Arguments @("run") -WorkingDirectory $minimalDir
    $minimalRunOk = $minimalRun.ExitCode -eq 0 -and $minimalRun.Stdout.Trim() -eq "minimal: hello"
    Assert-True "minimal altair run succeeds with expected output" $minimalRunOk (Get-OutputSummary $minimalRun)

    # 2. Multi-file project.
    Start-Scenario "multi-file project"
    $multiDir = Join-Path $tempRoot "multi-file"
    Copy-Example -Name "multi-file" -Destination $multiDir
    Assert-BuildAndRun -Label "multi-file" -ProjectDir $multiDir `
        -ArtifactPath (Join-Path $multiDir "build\example-multi-file.exe") `
        -ExpectedOutput "multi-file: 42"
    $multiPlan = Invoke-Altair -Arguments @("plan") -WorkingDirectory $multiDir
    $multiPlanOk = $multiPlan.ExitCode -eq 0 -and $multiPlan.Stdout.Contains("compile:nirqoba")
    Assert-True "multi-file plan reports the discovered sources" $multiPlanOk (Get-OutputSummary $multiPlan)

    # 3. Library linking (user32 import library).
    Start-Scenario "library linking"
    $libraryDir = Join-Path $tempRoot "library-linking"
    Copy-Example -Name "library-linking" -Destination $libraryDir
    Assert-BuildAndRun -Label "library-linking" -ProjectDir $libraryDir `
        -ArtifactPath (Join-Path $libraryDir "build\example-library-linking.exe") `
        -ExpectedOutput "library-linking: linked user32"

    # 4. Debug profile.
    Start-Scenario "Debug profile build and run"
    $debugDir = Join-Path $tempRoot "debug"
    Copy-Example -Name "debug" -Destination $debugDir
    $debugPlan = Invoke-Altair -Arguments @("plan", "--profile", "debug") -WorkingDirectory $debugDir
    $debugPlanOk = $debugPlan.ExitCode -eq 0 -and $debugPlan.Stdout.Contains("profile: debug")
    Assert-True "debug plan selects the debug profile" $debugPlanOk (Get-OutputSummary $debugPlan)
    Assert-BuildAndRun -Label "debug" -ProjectDir $debugDir `
        -ArtifactPath (Join-Path $debugDir "build\example-debug.exe") `
        -ExpectedOutput "debug: hello" -BuildArguments @("--profile", "debug")
    $debugRun = Invoke-Altair -Arguments @("run", "--profile", "debug") -WorkingDirectory $debugDir
    $debugRunOk = $debugRun.ExitCode -eq 0 -and $debugRun.Stdout.Trim() -eq "debug: hello"
    Assert-True "debug altair run succeeds with expected output" $debugRunOk (Get-OutputSummary $debugRun)

    # 5. Release profile.
    Start-Scenario "Release profile build and run"
    $releaseDir = Join-Path $tempRoot "release"
    Copy-Example -Name "release" -Destination $releaseDir
    $releasePlan = Invoke-Altair -Arguments @("plan", "--profile", "release") -WorkingDirectory $releaseDir
    $releasePlanOk = $releasePlan.ExitCode -eq 0 -and $releasePlan.Stdout.Contains("profile: release")
    Assert-True "release plan selects the release profile" $releasePlanOk (Get-OutputSummary $releasePlan)
    Assert-BuildAndRun -Label "release" -ProjectDir $releaseDir `
        -ArtifactPath (Join-Path $releaseDir "build\example-release.exe") `
        -ExpectedOutput "release: hello" -BuildArguments @("--profile", "release")
    $releaseRun = Invoke-Altair -Arguments @("run", "--profile", "release") -WorkingDirectory $releaseDir
    $releaseRunOk = $releaseRun.ExitCode -eq 0 -and $releaseRun.Stdout.Trim() -eq "release: hello"
    Assert-True "release altair run succeeds with expected output" $releaseRunOk (Get-OutputSummary $releaseRun)

    # 6. Custom compiler options.
    Start-Scenario "custom compiler options"
    $optionsDir = Join-Path $tempRoot "custom-compiler-options"
    Copy-Example -Name "custom-compiler-options" -Destination $optionsDir
    Assert-BuildAndRun -Label "custom-compiler-options" -ProjectDir $optionsDir `
        -ArtifactPath (Join-Path $optionsDir "build\example-custom-compiler-options.exe") `
        -ExpectedOutput "custom-compiler-options: hello"

    # 7. Custom output directory and filename.
    Start-Scenario "custom output directory and filename"
    $outputDir = Join-Path $tempRoot "custom-output"
    Copy-Example -Name "custom-output" -Destination $outputDir
    $customArtifact = Join-Path $outputDir "artifacts\out\custom-app.exe"
    Assert-BuildAndRun -Label "custom-output" -ProjectDir $outputDir `
        -ArtifactPath $customArtifact -ExpectedOutput "custom-output: hello"
    Assert-True "custom-output does not use the default build directory" (-not (Test-Path -LiteralPath (Join-Path $outputDir "build")))

    # 8. Invalid source: a prior good artifact must not survive a failed compile.
    Start-Scenario "invalid source leaves no stale executable"
    $invalidSourceDir = Join-Path $tempRoot "invalid-source"
    Copy-Example -Name "invalid-source" -Destination $invalidSourceDir
    $invalidSourceText = [System.IO.File]::ReadAllText((Join-Path $invalidSourceDir "src\main.nrqba"))
    $mainSourcePath = Join-Path $invalidSourceDir "src\main.nrqba"
    Write-Utf8File -Path $mainSourcePath -Text "import io;`n`nint function main() {`n    write_stdout(`"stale: hello\n`");`n    return 0;`n}`n"
    $staleArtifact = Join-Path $invalidSourceDir "build\example-invalid-source.exe"
    $staleBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $invalidSourceDir
    $staleBuildOk = $staleBuild.ExitCode -eq 0 -and (Test-Path -LiteralPath $staleArtifact -PathType Leaf)
    Assert-True "stale-artifact fixture builds successfully first" $staleBuildOk (Get-OutputSummary $staleBuild)
    $staleOutput = Get-ProgramOutput -Path $staleArtifact -WorkingDirectory $invalidSourceDir
    Assert-True "stale-artifact fixture initially prints stale output" ($staleOutput -eq "stale: hello")

    Write-Utf8File -Path $mainSourcePath -Text $invalidSourceText
    $invalidBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $invalidSourceDir
    Assert-True "invalid source fails the build" ($invalidBuild.ExitCode -ne 0) (Get-OutputSummary $invalidBuild)
    $invalidBuildReported = $invalidBuild.Stdout.Contains("compile:nirqoba: failed") -or $invalidBuild.Stderr.Contains("compile:nirqoba: failed")
    Assert-True "invalid source build reports the compiler failure" $invalidBuildReported (Get-OutputSummary $invalidBuild)
    Assert-True "failed compile removed the stale executable" (-not (Test-Path -LiteralPath $staleArtifact))
    $invalidRun = Invoke-Altair -Arguments @("run") -WorkingDirectory $invalidSourceDir
    $invalidRunRefused = $invalidRun.ExitCode -ne 0 `
        -and -not $invalidRun.Stdout.Contains("stale: hello") `
        -and -not (Test-Path -LiteralPath $staleArtifact)
    Assert-True "altair run refuses after a failed compile" $invalidRunRefused (Get-OutputSummary $invalidRun)

    # 9. Invalid manifest.
    Start-Scenario "invalid manifest"
    $invalidManifestDir = Join-Path $tempRoot "invalid-manifest"
    Copy-Example -Name "invalid-manifest" -Destination $invalidManifestDir
    $invalidManifestBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $invalidManifestDir
    Assert-True "invalid manifest fails the build" ($invalidManifestBuild.ExitCode -ne 0) (Get-OutputSummary $invalidManifestBuild)
    $invalidManifestDiagnostic = $invalidManifestBuild.Stderr.Contains("error[PARSE007]") -and $invalidManifestBuild.Stderr.Contains("unclosed project block")
    Assert-True "invalid manifest reports a located parse diagnostic" $invalidManifestDiagnostic (Get-OutputSummary $invalidManifestBuild)
    Assert-True "invalid manifest produces no artifact" (-not (Test-Path -LiteralPath (Join-Path $invalidManifestDir "build\example-invalid-manifest.exe")))
    $invalidManifestPlan = Invoke-Altair -Arguments @("plan") -WorkingDirectory $invalidManifestDir
    $invalidManifestPlanRejected = $invalidManifestPlan.ExitCode -ne 0 -and $invalidManifestPlan.Stderr.Contains("error[PARSE007]")
    Assert-True "plan also rejects the invalid manifest" $invalidManifestPlanRejected (Get-OutputSummary $invalidManifestPlan)

    # 10. Missing library.
    Start-Scenario "missing library"
    $missingLibDir = Join-Path $tempRoot "missing-library"
    Copy-Example -Name "missing-library" -Destination $missingLibDir
    $missingLibBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $missingLibDir
    Assert-True "missing library fails the build" ($missingLibBuild.ExitCode -ne 0) (Get-OutputSummary $missingLibBuild)
    $missingLibDiagnostic = $missingLibBuild.Stderr.Contains("error[NRQ5005]") -and $missingLibBuild.Stderr.Contains("altair_missing_library_xyz")
    Assert-True "missing library reports the library name and linker failure" $missingLibDiagnostic (Get-OutputSummary $missingLibBuild)
    Assert-True "missing library produces no artifact" (-not (Test-Path -LiteralPath (Join-Path $missingLibDir "build\example-missing-library.exe")))

    # 11. Incremental unchanged rebuild and single-file change.
    Start-Scenario "incremental unchanged rebuild and single-file change"
    $incrementalDir = Join-Path $tempRoot "incremental"
    Copy-Example -Name "incremental" -Destination $incrementalDir
    $incrementalArtifact = Join-Path $incrementalDir "build\example-incremental.exe"
    $firstBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $incrementalDir
    $firstSummary = [regex]::Match($firstBuild.Stdout, 'incremental summary: executed (\d+), up-to-date (\d+), skipped (\d+), compiler launches (\d+)')
    $firstBuildOk = $firstBuild.ExitCode -eq 0 -and $firstSummary.Success `
        -and [int]$firstSummary.Groups[4].Value -ge 1
    Assert-True "initial incremental build compiles sources" $firstBuildOk (Get-OutputSummary $firstBuild)
    $firstOutput = Get-ProgramOutput -Path $incrementalArtifact -WorkingDirectory $incrementalDir
    Assert-True "initial incremental executable prints expected output" ($firstOutput -eq "incremental: 3") ("got '$firstOutput'")

    $secondBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $incrementalDir
    $secondSummary = [regex]::Match($secondBuild.Stdout, 'incremental summary: executed (\d+), up-to-date (\d+), skipped (\d+), compiler launches (\d+)')
    $secondBuildOk = $secondBuild.ExitCode -eq 0 -and $secondSummary.Success `
        -and [int]$secondSummary.Groups[1].Value -eq 0 `
        -and [int]$secondSummary.Groups[4].Value -eq 0
    Assert-True "unchanged rebuild executes no tasks and launches no compiler" $secondBuildOk (Get-OutputSummary $secondBuild)

    Write-Utf8File -Path (Join-Path $incrementalDir "src\alpha.nrqba") -Text "module alpha;`n`npublic int function alpha_value() {`n    return 10;`n}`n"
    $changeBuild = Invoke-Altair -Arguments @("build") -WorkingDirectory $incrementalDir
    $changeSummary = [regex]::Match($changeBuild.Stdout, 'incremental summary: executed (\d+), up-to-date (\d+), skipped (\d+), compiler launches (\d+)')
    $changeBuildOk = $changeBuild.ExitCode -eq 0 -and $changeSummary.Success `
        -and [int]$changeSummary.Groups[4].Value -eq 1
    Assert-True "single-file change rebuilds once" $changeBuildOk (Get-OutputSummary $changeBuild)
    $changeOutput = Get-ProgramOutput -Path $incrementalArtifact -WorkingDirectory $incrementalDir
    Assert-True "rebuilt executable reflects the changed source" ($changeOutput -eq "incremental: 12") ("got '$changeOutput'")

    # 12. Project path containing spaces.
    Start-Scenario "project path containing spaces"
    $spacesRoot = Join-Path $tempRoot "space check"
    New-Item -ItemType Directory -Path $spacesRoot -Force | Out-Null
    $spacesDir = Join-Path $spacesRoot "project with spaces"
    Copy-Example -Name "minimal" -Destination $spacesDir
    Assert-BuildAndRun -Label "spaces" -ProjectDir $spacesDir `
        -ArtifactPath (Join-Path $spacesDir "build\example-minimal.exe") `
        -ExpectedOutput "minimal: hello"
    $spacesRun = Invoke-Altair -Arguments @("run") -WorkingDirectory $spacesDir
    $spacesRunOk = $spacesRun.ExitCode -eq 0 -and $spacesRun.Stdout.Trim() -eq "minimal: hello"
    Assert-True "altair run works from a path with spaces" $spacesRunOk (Get-OutputSummary $spacesRun)

    # 13. Installed executable resolved through PATH, Debug and Release.
    Start-Scenario "installed executable resolved through PATH (Debug and Release)"
    $installRoot = Join-Path $tempRoot "installed program files"
    $installDir = Join-Path $installRoot "Altair"
    $installResult = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "install.ps1"),
        "-InstallDirectory", $installDir,
        "-Source", $exePath,
        "-NoPath"
    )
    Assert-True "acceptance install succeeds" ($installResult.ExitCode -eq 0) (Get-OutputSummary $installResult)
    $installedExe = Join-Path $installDir "altair.exe"
    $verifyResult = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "verify-install.ps1"),
        "-InstallDirectory", $installDir
    )
    Assert-True "acceptance install verifies" ($verifyResult.ExitCode -eq 0) (Get-OutputSummary $verifyResult)

    $env:Path = "$installDir;$originalPath"
    $resolved = Get-Command altair -ErrorAction SilentlyContinue
    $pathMatches = $false
    if ($null -ne $resolved) {
        $pathMatches = [System.IO.Path]::GetFullPath($resolved.Source).Equals(
            [System.IO.Path]::GetFullPath($installedExe), [System.StringComparison]::OrdinalIgnoreCase)
    }
    Assert-True "acceptance altair resolves to the isolated install via PATH" $pathMatches

    $arbitraryDir = Join-Path $tempRoot "arbitrary working directory"
    New-Item -ItemType Directory -Path $arbitraryDir -Force | Out-Null
    $newResult = Invoke-Process -FilePath "altair" -Arguments @("new", "Acceptance Installed") -WorkingDirectory $arbitraryDir
    $newOk = $newResult.ExitCode -eq 0 -and $newResult.Stdout.Contains("created project 'acceptance-installed'")
    Assert-True "installed altair scaffolds a new project" $newOk (Get-OutputSummary $newResult)
    $installedProject = Join-Path $arbitraryDir "Acceptance Installed"
    $installedDebug = Invoke-Process -FilePath "altair" -Arguments @("run", "--profile", "debug") -WorkingDirectory $installedProject
    $installedDebugOk = $installedDebug.ExitCode -eq 0 -and $installedDebug.Stdout.Contains("Hello from acceptance-installed!")
    Assert-True "installed altair run --profile debug succeeds" $installedDebugOk (Get-OutputSummary $installedDebug)
    $debugArtifact = Test-Path -LiteralPath (Join-Path $installedProject "build\acceptance-installed.exe") -PathType Leaf
    Assert-True "installed altair debug run produced the executable" $debugArtifact
    $installedRelease = Invoke-Process -FilePath "altair" -Arguments @("run", "--profile", "release") -WorkingDirectory $installedProject
    $installedReleaseOk = $installedRelease.ExitCode -eq 0 -and $installedRelease.Stdout.Contains("Hello from acceptance-installed!")
    Assert-True "installed altair run --profile release succeeds" $installedReleaseOk (Get-OutputSummary $installedRelease)

    $uninstallResult = Invoke-Process -FilePath "powershell" -Arguments @(
        "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $PSScriptRoot "uninstall.ps1"),
        "-InstallDirectory", $installDir,
        "-NoPath"
    )
    Assert-True "acceptance uninstall succeeds" ($uninstallResult.ExitCode -eq 0) (Get-OutputSummary $uninstallResult)
    Assert-True "acceptance uninstall removed altair.exe" (-not (Test-Path -LiteralPath $installedExe))
}
catch {
    Write-Host "acceptance: unexpected failure: $_"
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
    Write-Host "acceptance: FAILED ($($script:Failures) failed, $($script:Passes) passed, $scenarioCount scenarios)"
    exit 1
}
Write-Host "acceptance: all $($script:Passes) checks passed across $scenarioCount scenarios"
exit 0
