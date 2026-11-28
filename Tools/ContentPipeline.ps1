# Runs the content pipeline headless (imports assets, builds materials, creates L_Village).
# Usage: powershell -ExecutionPolicy Bypass -File Tools\ContentPipeline.ps1 [-EnginePath ...]

param([string]$EnginePath = "")

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\ue_common.ps1"

$ProjectRoot = Get-DivestanProjectRoot
$UProject = Join-Path $ProjectRoot "Divestan.uproject"
$Script = Join-Path $ProjectRoot "Tools\build_content.py"
$Engine = Find-UnrealEngine -Hint $EnginePath

if (-not $Engine) { throw "Unreal Engine not found. Run Tools\Setup.ps1 first." }

$Cmd = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
Write-Host "Running content pipeline..." -ForegroundColor Cyan
& $Cmd "$UProject" -run=pythonscript -script="$Script" -unattended -nosplash -nop4 -stdout -FullStdOutLogOutput
if ($LASTEXITCODE -ne 0) { throw "Content pipeline failed ($LASTEXITCODE)" }

Write-Host "Content ready. Map: /Game/Divestan/Maps/L_Village" -ForegroundColor Green
