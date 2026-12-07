# Divestan - environment check + first build.
# Usage:  powershell -ExecutionPolicy Bypass -File Tools\Setup.ps1
#         powershell -ExecutionPolicy Bypass -File Tools\Setup.ps1 -EnginePath "D:\Epic Games\UE_5.4"

param(
    [string]$EnginePath = ""
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\ue_common.ps1"

$ProjectRoot = Get-DivestanProjectRoot
$UProject = Join-Path $ProjectRoot "Divestan.uproject"

Write-Host "=== Divestan setup ===" -ForegroundColor Cyan
Write-Host "Project : $ProjectRoot"
Write-Host "Free M: : $(Get-FreeSpaceGb 'M') GB"
Write-Host "Free C: : $(Get-FreeSpaceGb 'C') GB"

$Engine = Find-UnrealEngine -Hint $EnginePath
if (-not $Engine) {
    Write-Host ""
    Write-Host "Unreal Engine was not found." -ForegroundColor Yellow
    Write-Host "Install Unreal Engine 5.8.x (a compiled installed build is already present on M:)." -ForegroundColor Yellow
    Write-Host "Estimated space: engine 45-60 GB + project derived data 15-30 GB + package 5-8 GB."
    Write-Host "Then re-run this script with: -EnginePath 'M:\Unreal.Engine-v5.8.4-Compiled_www.P30Day.ir\UE_5.8'"
    exit 2
}

Write-Host "Engine  : $Engine" -ForegroundColor Green

if (-not (Test-MsvcToolchain)) {
    Write-Host ""
    Write-Host "Visual Studio C++ toolchain not found." -ForegroundColor Yellow
    Write-Host "Install 'Visual Studio 2022 Build Tools' with 'Desktop development with C++'"
    Write-Host "(MSVC v143 + Windows 10/11 SDK). Approx. 8-15 GB."
    Write-Host "Then re-run this script."
    exit 3
}

$Generate = Join-Path $Engine "Engine\Build\BatchFiles\GenerateProjectFiles.bat"
$Build = Join-Path $Engine "Engine\Build\BatchFiles\Build.bat"

if (Test-Path $Generate) {
    Write-Host "Generating project files..." -ForegroundColor Cyan
    & $Generate "$UProject" -game -rocket -progress
    if ($LASTEXITCODE -ne 0) { throw "GenerateProjectFiles failed ($LASTEXITCODE)" }
} else {
    Write-Host "Installed build detected (no GenerateProjectFiles.bat); skipping." -ForegroundColor Yellow
}

Write-Host "Compiling DivestanEditor (Development)..." -ForegroundColor Cyan
& $Build DivestanEditor Win64 Development "$UProject" -waitmutex
if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)" }

Write-Host ""
Write-Host "Build succeeded." -ForegroundColor Green
Write-Host "Next: Tools\ContentPipeline.ps1  (imports font/audio/textures and creates L_Village)"
Write-Host "Then: Tools\RunEditor.ps1 or Tools\RunGame.ps1"
