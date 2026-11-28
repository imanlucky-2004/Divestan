# Launches the game standalone (no editor), windowed 1280x720.
# Usage: powershell -ExecutionPolicy Bypass -File Tools\RunGame.ps1 [-EnginePath ...] [-Fullscreen]

param(
    [string]$EnginePath = "",
    [switch]$Fullscreen
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\ue_common.ps1"

$ProjectRoot = Get-DivestanProjectRoot
$UProject = Join-Path $ProjectRoot "Divestan.uproject"
$Engine = Find-UnrealEngine -Hint $EnginePath
if (-not $Engine) { throw "Unreal Engine not found." }

$Exe = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
$mode = if ($Fullscreen) { "-fullscreen" } else { "-windowed -ResX=1280 -ResY=720" }
$args = "`"$UProject`" -game $mode -log"
Start-Process -FilePath $Exe -ArgumentList $args
Write-Host "Game launching (Development). Close the window to quit." -ForegroundColor Green
