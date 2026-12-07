Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WinCap {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hwnd, IntPtr hdc, uint flags);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
}
"@
$gamePid = [int]$args[0]
$name = $args[1]
$game = Get-Process -Id $gamePid
$h = $game.MainWindowHandle
if ($h -eq 0) { Write-Output "no game window"; exit 1 }

# Minimize every other visible window so the capture is not occluded.
Get-Process | Where-Object { $_.MainWindowHandle -ne 0 -and $_.Id -ne $gamePid } | ForEach-Object {
  [WinCap]::ShowWindow($_.MainWindowHandle, 6) | Out-Null
}
Start-Sleep -Milliseconds 500

if ([WinCap]::IsIconic($h)) { [WinCap]::ShowWindow($h, 9) | Out-Null }
[WinCap]::ShowWindow($h, 5) | Out-Null
[WinCap]::SetWindowPos($h, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[WinCap]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero)
[WinCap]::SetForegroundWindow($h) | Out-Null
[WinCap]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
Start-Sleep -Milliseconds 1500

$r = New-Object WinCap+RECT
[WinCap]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
Write-Output "rect=$($r.Left),$($r.Top) ${w}x${hh}"
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($r.Left, $r.Top, 0, 0, $bmp.Size)
$dir = 'M:\Divestan\Saved\Screenshots'
New-Item -ItemType Directory -Force $dir | Out-Null
$out = Join-Path $dir $name
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "saved=$out"
