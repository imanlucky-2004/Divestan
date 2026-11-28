# Opens the project in the Unreal Editor.
# Usage: powershell -ExecutionPolicy Bypass -File Tools\RunEditor.ps1 [-EnginePath ...]

param([string]$EnginePath = "")

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\ue_common.ps1"

$ProjectRoot = Get-DivestanProjectRoot
$UProject = Join-Path $ProjectRoot "Divestan.uproject"
$Engine = Find-UnrealEngine -Hint $EnginePath
if (-not $Engine) { throw "Unreal Engine not found." }

$Exe = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
Start-Process -FilePath $Exe -ArgumentList "`"$UProject`""
Write-Host "Editor launching..." -ForegroundColor Green
