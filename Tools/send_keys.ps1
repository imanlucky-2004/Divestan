Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class SendKeysGame {
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int max);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  public static List<IntPtr> GetWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows((h, l) => { if (IsWindowVisible(h)) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
}
"@
$game = [IntPtr]::Zero
foreach ($h in [SendKeysGame]::GetWindows()) {
    $sb = New-Object System.Text.StringBuilder 512
    [SendKeysGame]::GetWindowText($h, $sb, 512) | Out-Null
    if ($sb.ToString() -match 'PCD3D|Development') { $game = $h; break }
}
if ($game -eq [IntPtr]::Zero) { Write-Output "no game window"; exit 1 }
[SendKeysGame]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero)
[SendKeysGame]::ShowWindow($game, 9) | Out-Null
[SendKeysGame]::SetWindowPos($game, [IntPtr](-1), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[SendKeysGame]::SetForegroundWindow($game) | Out-Null
[SendKeysGame]::SetWindowPos($game, [IntPtr](-2), 0, 0, 0, 0, 0x0001 -bor 0x0002 -bor 0x0040) | Out-Null
[SendKeysGame]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
Start-Sleep -Milliseconds 1000
# Tab a few times, then Enter
for ($i = 0; $i -lt 2; $i++) {
    [SendKeysGame]::keybd_event(0x09, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [SendKeysGame]::keybd_event(0x09, 0, 2, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 250
}
[SendKeysGame]::keybd_event(0x0D, 0, 0, [UIntPtr]::Zero)
Start-Sleep -Milliseconds 120
[SendKeysGame]::keybd_event(0x0D, 0, 2, [UIntPtr]::Zero)
Write-Output "sent Tab Tab Enter to $game"
