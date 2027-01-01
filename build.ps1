# DEMO-OS 2.2 build script: assembles boot + 32-bit kernel, produces os.img
$ErrorActionPreference = "Stop"
$dir = $PSScriptRoot
$nas = $null
foreach ($c in @("$env:LOCALAPPDATA\bin\NASM\nasm.exe", "C:\Program Files\NASM\nasm.exe")) {
    if (Test-Path $c) { $nas = $c; break }
}
if (-not $nas) {
    $cmd = Get-Command nasm -ErrorAction SilentlyContinue
    if ($cmd) { $nas = $cmd.Source }
}
if (-not $nas) { throw "NASM not found: install NASM and put nasm.exe on PATH (or in C:\Program Files\NASM)." }
Set-Location $dir

# 1. kernel (32-bit protected-mode kernel, org 0x10000)
& $nas -f bin kernel.asm -l kernel.lst -o kernel.bin
if ($LASTEXITCODE -ne 0) { throw "kernel.asm failed to assemble" }
$klen = (Get-Item kernel.bin).Length
$sectors = [math]::Ceiling($klen / 512)
Write-Host "kernel.bin: $klen bytes -> $sectors sectors"
if ($sectors -gt 2400) { throw "kernel too large ($klen bytes)" }

# pad kernel to exact sector multiple
$pad = $sectors * 512 - $klen
if ($pad -gt 0) {
    $fs = [System.IO.File]::Open("$dir\kernel.bin", 'Append')
    $buf = New-Object byte[] $pad
    $fs.Write($buf, 0, $pad)
    $fs.Close()
}

# 2. boot sector
& $nas -f bin "-dKERNEL_SECTORS=$sectors" boot.asm -o boot.bin
if ($LASTEXITCODE -ne 0) { throw "boot.asm failed to assemble" }
$blen = (Get-Item boot.bin).Length
if ($blen -ne 512) { throw "boot.bin is $blen bytes (expected exactly 512)" }

# 3. combine into floppy image
$boot = [System.IO.File]::ReadAllBytes("$dir\boot.bin")
$kernel = [System.IO.File]::ReadAllBytes("$dir\kernel.bin")
$img = $boot + $kernel
[System.IO.File]::WriteAllBytes("$dir\os.img", $img)
Write-Host "os.img built OK: $($img.Length) bytes (boot 512 + kernel $($kernel.Length))"
