[CmdletBinding()]
param(
    [string]$Root = (Split-Path -Parent (Split-Path -Parent $PSCommandPath)),
    [string]$Configuration = "Release",
    [string]$BuildDirName = "build"
)

$ErrorActionPreference = "Stop"
$buildDir = Join-Path $Root $BuildDirName
$candidates = @(
    Join-Path $buildDir "$Configuration\otpcb_cli.exe",
    Join-Path $buildDir "otpcb_cli.exe"
)
$cli = $null
foreach ($candidate in $candidates) {
    if (Test-Path -LiteralPath $candidate) {
        $cli = $candidate
        break
    }
}
if (-not $cli) {
    Write-Warning "otpcb_cli.exe not found; quick test skipped"
    return
}
$env:OTPCB_ROOT = $Root
$commands = @("prep","segment","vector","vias","connect","twin")
foreach ($cmd in $commands) {
    Write-Host "Running $cmd"
    & $cli $cmd --root $Root | Tee-Object -FilePath (Join-Path $Root "logs\quick_test_$cmd.log") -Append
}