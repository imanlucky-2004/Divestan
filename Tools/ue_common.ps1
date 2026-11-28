# Shared helpers for the Divestan PowerShell scripts.
# Usage:  . "$PSScriptRoot\ue_common.ps1"

function Get-DivestanProjectRoot {
    return (Split-Path -Parent $PSScriptRoot)
}

function Find-UnrealEngine {
    param([string]$Hint = "")

    $candidates = New-Object System.Collections.Generic.List[string]
    if ($Hint) { $candidates.Add($Hint) }
    if ($env:UE_ROOT) { $candidates.Add($env:UE_ROOT) }

    # Launcher-installed engines
    $roots = @(
        "C:\Program Files\Epic Games",
        "D:\Epic Games",
        "E:\Epic Games",
        "F:\Epic Games",
        "H:\Epic Games",
        "M:\Epic Games"
    )
    foreach ($root in $roots) {
        if (Test-Path $root) {
            Get-ChildItem -Path $root -Directory -Filter "UE_5.*" -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending |
                ForEach-Object { $candidates.Add($_.FullName) }
        }
    }

    # Source builds registered by the launcher
    $buildsKey = "HKCU:\Software\Epic Games\Unreal Engine\Builds"
    if (Test-Path $buildsKey) {
        $props = Get-ItemProperty $buildsKey
        foreach ($p in $props.PSObject.Properties) {
            if ($p.Name -notlike "PS*" -and $p.Value) { $candidates.Add([string]$p.Value) }
        }
    }

    foreach ($candidate in $candidates) {
        if (-not $candidate) { continue }
        $exe = Join-Path $candidate "Engine\Binaries\Win64\UnrealEditor.exe"
        if (Test-Path $exe) { return (Resolve-Path $candidate).Path }
    }
    return $null
}

function Test-MsvcToolchain {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { return $false }
    $install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    return [bool]$install
}

function Get-FreeSpaceGb {
    param([string]$Drive = "M")
    $d = Get-PSDrive -Name $Drive -ErrorAction SilentlyContinue
    if ($d) { return [math]::Round($d.Free / 1GB, 1) }
    return -1
}
