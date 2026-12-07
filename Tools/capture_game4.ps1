Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class WinCap4 {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  public static List<IntPtr> GetWindows(uint pid) {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p == pid && IsWindowVisible(h)) list.Add(h);
      return true;
    }, IntPtr.Zero);
    return list;
  }
}
"@
$pidToFind = [uint32]$args[0]
$name = $args[1]
$wins = [WinCap4]::GetWindows($pidToFind)
$console = [IntPtr]::Zero
$game = [IntPtr]::Zero
$gameArea = 0
foreach ($h in $wins) {
    $sb = New-Object System.Text.StringBuilder 512
    [WinCap4]::GetWindowText($h, $sb, 512) | Out-Null
    $title = $sb.ToString()
    $r = New-Object WinCap4+RECT
    [WinCap4]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
    Write-Output ("candidate hwnd={0} {1}x{2} title='{3}'" -f $h, $w, $hh, $title)
    if ($title -match 'UnrealEditor\.exe') { $console = $h; continue }
    if ($w -gt 200 -and $hh -gt 200) {
        $area = $w * $hh
        if ($area -gt $gameArea) { $gameArea = $area; $game = $h }
    }
}
if ($console -ne [IntPtr]::Zero) { [WinCap4]::ShowWindow($console, 0) | Out-Null; Write-Output "hid console $console" }
if ($game -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
[WinCap4]::ShowWindow($game, 9) | Out-Null
[WinCap4]::SetWindowPos($game, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[WinCap4]::SetForegroundWindow($game) | Out-Null
Start-Sleep -Milliseconds 1200
$r = New-Object WinCap4+RECT
[WinCap4]::GetWindowRect($game, [ref]$r) | Out-Null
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
