Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class AnyGameCap {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  public static List<IntPtr> GetWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => {
      if (IsWindowVisible(h)) list.Add(h);
      return true;
    }, IntPtr.Zero);
    return list;
  }
}
"@
$name = $args[0]
$wins = [AnyGameCap]::GetWindows()
$game = [IntPtr]::Zero
$gameArea = 0
foreach ($h in $wins) {
    $sb = New-Object System.Text.StringBuilder 512
    [AnyGameCap]::GetWindowText($h, $sb, 512) | Out-Null
    $title = $sb.ToString()
    $r = New-Object AnyGameCap+RECT
    [AnyGameCap]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
    if ($title -match 'PCD3D|Development') {
        Write-Output ("game candidate {0}x{1} '{2}'" -f $w, $hh, $title)
        if ($w * $hh -gt $gameArea) { $gameArea = $w * $hh; $game = $h }
    } elseif ($title -match 'Divestan\.exe|UnrealEditor\.exe') {
        [AnyGameCap]::ShowWindow($h, 0) | Out-Null
    }
}
if ($game -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
[AnyGameCap]::ShowWindow($game, 9) | Out-Null
[AnyGameCap]::SetWindowPos($game, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[AnyGameCap]::SetForegroundWindow($game) | Out-Null
Start-Sleep -Milliseconds 1500
$r = New-Object AnyGameCap+RECT
[AnyGameCap]::GetWindowRect($game, [ref]$r) | Out-Null
$w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($r.Left, $r.Top, 0, 0, $bmp.Size)
$dir = 'M:\Divestan\Saved\Screenshots'
New-Item -ItemType Directory -Force $dir | Out-Null
$out = Join-Path $dir $name
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "captured $w x $hh -> $out"
