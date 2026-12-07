Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class PWCap {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  public static List<IntPtr> GetWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => { if (IsWindowVisible(h)) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
}
"@
$name = $args[0]
$game = [IntPtr]::Zero
$area = 0
foreach ($h in [PWCap]::GetWindows()) {
    $sb = New-Object System.Text.StringBuilder 512
    [PWCap]::GetWindowText($h, $sb, 512) | Out-Null
    if ($sb.ToString() -notmatch 'PCD3D|Development') { continue }
    $r = New-Object PWCap+RECT
    [PWCap]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
    if ($w * $hh -gt $area) { $area = $w * $hh; $game = $h }
}
if ($game -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
$r = New-Object PWCap+RECT
[PWCap]::GetWindowRect($game, [ref]$r) | Out-Null
$w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
$ok = [PWCap]::PrintWindow($game, $hdc, 2)
$g.ReleaseHdc($hdc)
$g.Dispose()
$dir = 'M:\Divestan\Saved\Screenshots'
New-Item -ItemType Directory -Force $dir | Out-Null
$out = Join-Path $dir $name
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Write-Output "printwindow=$ok size=${w}x${hh} -> $out"
