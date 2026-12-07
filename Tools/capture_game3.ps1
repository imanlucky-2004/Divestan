$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class WinEnum2 {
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
$wins = [WinEnum2]::GetWindows($pidToFind)
$best = [IntPtr]::Zero
$bestScore = -1
foreach ($h in $wins) {
    $sb = New-Object System.Text.StringBuilder 512
    [WinEnum2]::GetWindowText($h, $sb, 512) | Out-Null
    $title = $sb.ToString()
    $r = New-Object WinEnum2+RECT
    [WinEnum2]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
    Write-Output ("candidate hwnd={0} {1}x{2} title='{3}'" -f $h, $w, $hh, $title)
    if ($w -lt 200 -or $hh -lt 200) { continue }
    $score = $w * $hh
    if ($title -match 'PCD3D|Development|Divestan|د یوستان|دیوستان') { $score += 10000000 }
    if ($score -gt $bestScore) { $bestScore = $score; $best = $h }
}
if ($best -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
[WinEnum2]::ShowWindow($best, 9) | Out-Null
[WinEnum2]::SetWindowPos($best, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[WinEnum2]::SetForegroundWindow($best) | Out-Null
Start-Sleep -Milliseconds 1200
$r = New-Object WinEnum2+RECT
[WinEnum2]::GetWindowRect($best, [ref]$r) | Out-Null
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
