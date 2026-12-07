Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class ForceClick {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  public static List<IntPtr> GetWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => { if (IsWindowVisible(h)) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
}
"@
$x = [int]$args[0]
$y = [int]$args[1]
$game = [IntPtr]::Zero
foreach ($h in [ForceClick]::GetWindows()) {
    $sb = New-Object System.Text.StringBuilder 512
    [ForceClick]::GetWindowText($h, $sb, 512) | Out-Null
    if ($sb.ToString() -match 'PCD3D|Development') { $game = $h; break }
}
if ($game -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
[ForceClick]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero)
[ForceClick]::ShowWindow($game, 9) | Out-Null
[ForceClick]::SetWindowPos($game, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[ForceClick]::SetForegroundWindow($game) | Out-Null
[ForceClick]::SetWindowPos($game, [IntPtr](-2), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[ForceClick]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
Start-Sleep -Milliseconds 1200
[ForceClick]::SetCursorPos($x, $y) | Out-Null
Start-Sleep -Milliseconds 400
for ($i = 0; $i -lt 3; $i++) {
    [ForceClick]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 120
    [ForceClick]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 500
}
Write-Output "clicked $x,$y on $game"
