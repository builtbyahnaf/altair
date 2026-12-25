#requires -Version 5.1
<#
.SYNOPSIS
    Removes an installed Altair executable.

.DESCRIPTION
    Deletes `altair.exe` from `-InstallDirectory` (default:
    `C:\Program Files\Altair`), removes the directory only when it is empty,
    and removes the directory entry from the user (or machine) PATH unless
    `-NoPath` is passed. Unrelated files in the directory are preserved and
    reported. Missing installations are not an error. Permission problems are
    reported with an elevation hint. Nothing else on the system is modified.
#>

param(
    [string]$InstallDirectory = "C:\Program Files\Altair",
    [switch]$NoPath,
    [ValidateSet("User", "Machine")]
    [string]$PathScope = "User"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Continue"

if (-not [System.IO.Path]::IsPathRooted($InstallDirectory)) {
    $InstallDirectory = Join-Path (Get-Location).Path $InstallDirectory
}
$InstallDirectory = [System.IO.Path]::GetFullPath($InstallDirectory)
$installedExe = Join-Path $InstallDirectory "altair.exe"

if (Test-Path -LiteralPath $installedExe) {
    try {
        Remove-Item -LiteralPath $installedExe -Force -ErrorAction Stop
        Write-Host "uninstall: removed $installedExe"
    }
    catch {
        Write-Host "uninstall: could not remove '$installedExe': $($_.Exception.Message)"
        Write-Host "  Close any running altair process, or run from an elevated PowerShell for a machine-wide install."
        exit 1
    }
}
else {
    Write-Host "uninstall: altair.exe was not present in $InstallDirectory"
}

if (Test-Path -LiteralPath $InstallDirectory) {
    $remaining = @(Get-ChildItem -LiteralPath $InstallDirectory -Force -ErrorAction SilentlyContinue)
    if ($remaining.Count -eq 0) {
        try {
            Remove-Item -LiteralPath $InstallDirectory -Force -ErrorAction Stop
            Write-Host "uninstall: removed empty directory $InstallDirectory"
        }
        catch {
            Write-Host "uninstall: could not remove directory '$InstallDirectory': $($_.Exception.Message)"
            exit 1
        }
    }
    else {
        Write-Host "uninstall: kept '$InstallDirectory' because it contains other files"
    }
}

if (-not $NoPath) {
    $environmentScope = "User"
    $registryScope = [EnvironmentVariableTarget]::User
    if ($PathScope -eq "Machine") {
        $environmentScope = "Machine"
        $registryScope = [EnvironmentVariableTarget]::Machine
    }
    $currentPath = [Environment]::GetEnvironmentVariable("Path", $registryScope)
    if ($null -ne $currentPath -and $currentPath.Trim() -ne "") {
        $normalizedTarget = $InstallDirectory.TrimEnd("\")
        $kept = New-Object System.Collections.Generic.List[string]
        $removedCount = 0
        foreach ($entry in ($currentPath -split ";")) {
            if ($entry.Trim() -eq "") {
                continue
            }
            if ($entry.TrimEnd("\").Equals($normalizedTarget, [System.StringComparison]::OrdinalIgnoreCase)) {
                $removedCount += 1
                continue
            }
            $kept.Add($entry)
        }
        if ($removedCount -gt 0) {
            try {
                [Environment]::SetEnvironmentVariable("Path", ($kept -join ";"), $registryScope)
                Write-Host "uninstall: removed '$InstallDirectory' from the $environmentScope PATH"
                Write-Host "uninstall: open a new terminal for the PATH change to take effect"
            }
            catch {
                Write-Host "uninstall: could not update the $environmentScope PATH: $($_.Exception.Message)"
                exit 1
            }
        }
        else {
            Write-Host "uninstall: '$InstallDirectory' was not on the $environmentScope PATH"
        }
    }
}
else {
    Write-Host "uninstall: PATH was not modified (-NoPath)"
}

Write-Host "uninstall: complete"
exit 0
