Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class ScreenCap {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr value);
  [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  public static List<IntPtr> GetWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => { if (IsWindowVisible(h)) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
}
"@
[ScreenCap]::SetProcessDpiAwarenessContext([IntPtr](-4)) | Out-Null
$name = $args[0]
$game = [IntPtr]::Zero
foreach ($h in [ScreenCap]::GetWindows()) {
    $sb = New-Object System.Text.StringBuilder 512
    [ScreenCap]::GetWindowText($h, $sb, 512) | Out-Null
    $t = $sb.ToString()
    if ($t -match 'PCD3D|Development') { $game = $h }
    elseif ($t -match 'Security|Divestan\.exe|UnrealEditor\.exe') { [ScreenCap]::ShowWindow($h, 0) | Out-Null }
}
if ($game -ne [IntPtr]::Zero) {
    [ScreenCap]::ShowWindow($game, 9) | Out-Null
    [ScreenCap]::SetWindowPos($game, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
    [ScreenCap]::SetForegroundWindow($game) | Out-Null
}
Start-Sleep -Milliseconds 1500
$w = [ScreenCap]::GetSystemMetrics(0)
$h = [ScreenCap]::GetSystemMetrics(1)
Write-Output "screen=${w}x${h}"
$bmp = New-Object System.Drawing.Bitmap $w, $h
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen(0, 0, 0, 0, $bmp.Size)
$dir = 'M:\Divestan\Saved\Screenshots'
New-Item -ItemType Directory -Force $dir | Out-Null
$out = Join-Path $dir $name
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "saved $out"
