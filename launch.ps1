# Demo OS 2.0 launcher: starts QEMU with the Demo OS floppy image. The guest
# runs a native VBE 1280x800x32 mode, so we size the QEMU window so its drawing
# area is exactly 1280x800 (1:1, pixel-sharp, no scaling blur), centered on the
# primary screen. Closing the QEMU window quits cleanly.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class DemoOsWin {
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr hWnd, int X, int Y, int W, int H, bool repaint);
}
"@

$qemu = $null
foreach ($c in @('C:\Program Files\qemu\qemu-system-i386.exe', 'C:\Program Files\qemu\qemu-system-x86_64.exe')) {
    if (Test-Path $c) { $qemu = $c; break }
}
if (-not $qemu) {
    $cmd = Get-Command qemu-system-i386 -ErrorAction SilentlyContinue
    if ($cmd) { $qemu = $cmd.Source }
}
if (-not $qemu) { throw "QEMU not found: install QEMU (qemu-system-i386) and add it to PATH or C:\Program Files\qemu." }
$img = Join-Path $PSScriptRoot 'os.img'
if (-not (Test-Path $img)) { throw "os.img not found - run build.ps1 first." }
$qargs = @(
    '-name', '"Demo OS"',
    '-m', '128',
    '-drive', "file=$img,format=raw,if=floppy",
    '-vga', 'std',
    '-display', 'gtk,zoom-to-fit=on',
    '-rtc', 'base=localtime',
    '-monitor', 'none'
)
# PC speaker audio needs an explicit audio backend. Try SDL then DirectSound;
# if neither can open a sound device, fall back to running silently.
$p = $null
foreach ($adev in @('sdl', 'dsound')) {
    $a = $qargs + @('-machine', 'pcspk-audiodev=snd0', '-audiodev', "$adev,id=snd0")
    $p = Start-Process -FilePath $qemu -ArgumentList $a -PassThru
    Start-Sleep -Milliseconds 1500
    if (-not $p.HasExited) { break }
    $p = $null
}
if ($null -eq $p) {
    $p = Start-Process -FilePath $qemu -ArgumentList $qargs -PassThru
}

# Wait up to 8 s for the QEMU window to appear.
$h = [IntPtr]::Zero
for ($i = 0; $i -lt 80; $i++) {
    Start-Sleep -Milliseconds 100
    if ($p.HasExited) { break }
    $p.Refresh()
    if ($p.MainWindowHandle -ne [IntPtr]::Zero) { $h = $p.MainWindowHandle; break }
}
if ($h -ne [IntPtr]::Zero) {
    # Let GTK finish its initial layout before measuring.
    Start-Sleep -Milliseconds 800
    $wr = New-Object 'DemoOsWin+RECT'
    $cr = New-Object 'DemoOsWin+RECT'
    if ([DemoOsWin]::GetWindowRect($h, [ref]$wr) -and [DemoOsWin]::GetClientRect($h, [ref]$cr)) {
        $ow = $wr.Right - $wr.Left          # outer window size
        $oh = $wr.Bottom - $wr.Top
        $cw = $cr.Right - $cr.Left          # display area (client) size
        $ch = $cr.Bottom - $cr.Top
        $frameW = $ow - $cw                 # window borders + title bar
        $frameH = $oh - $ch
        if ($cw -gt 0 -and $ch -gt 0) {
            $wa = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
            # QEMU's GTK window keeps a 25 px menu strip inside the client
            # area; the drawing area below it shows the guest image. The guest
            # runs native VBE 1280x800x32, so target a 1280x800 drawing area at
            # scale 1.0 for a pixel-perfect (unblurred) picture.
            $menuH = 25
            $gw0 = 1280
            $gh0 = 800
            $maxClientW = $wa.Width - 24 - $frameW
            $maxClientH = $wa.Height - 24 - $frameH - $menuH
            $scale = 1.0
            if ($gw0 * $scale -gt $maxClientW) { $scale = [Math]::Min($scale, $maxClientW / $gw0) }
            if ($gh0 * $scale -gt $maxClientH) { $scale = [Math]::Min($scale, $maxClientH / $gh0) }
            $w = [int]($gw0 * $scale) + $frameW
            $ht = [int]($gh0 * $scale) + $menuH + $frameH
            $x = $wa.X + [int](($wa.Width - $w) / 2)
            $y = $wa.Y + [int](($wa.Height - $ht) / 2)
            [DemoOsWin]::MoveWindow($h, $x, $y, $w, $ht, $true) | Out-Null
            # Second call makes sure GTK applies the new size after layout settles.
            Start-Sleep -Milliseconds 250
            [DemoOsWin]::MoveWindow($h, $x, $y, $w, $ht, $true) | Out-Null
        }
    }
}
