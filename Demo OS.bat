@echo off
rem Demo OS 2.0 - 32-bit desktop in an emulator
rem Starts QEMU with the Demo OS image; the window opens at a native,
rem pixel-sharp 1280x800 (centered). Use the mouse: click desktop icons
rem or the Start button (bottom-left) to open apps and the menu.
rem Close the QEMU window to quit. This does not affect real Windows.
start "" powershell -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "%~dp0launch.ps1"
