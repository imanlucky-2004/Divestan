# Packages a standalone Windows build into M:\Divestan\Dist.
# Usage: powershell -ExecutionPolicy Bypass -File Tools\Cook.ps1 [-EnginePath ...] [-Configuration Shipping]

param(
    [string]$EnginePath = "",
    [string]$Configuration = "Development"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\ue_common.ps1"

$ProjectRoot = Get-DivestanProjectRoot
$UProject = Join-Path $ProjectRoot "Divestan.uproject"
$Engine = Find-UnrealEngine -Hint $EnginePath
if (-not $Engine) { throw "Unreal Engine not found." }

$RunUAT = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
$Out = Join-Path $ProjectRoot "Dist"

Write-Host "Cooking + packaging ($Configuration)..." -ForegroundColor Cyan
& $RunUAT BuildCookRun `
    -project="$UProject" `
    -noP4 -platform=Win64 -clientconfig=$Configuration `
    -cook -build -stage -pak -iostore -compressed -prereqs `
    -archive -archivedirectory="$Out"

if ($LASTEXITCODE -ne 0) { throw "Packaging failed ($LASTEXITCODE)" }
Write-Host "Package written to $Out" -ForegroundColor Green
