@echo off
setlocal
cd /d "%~dp0"
echo LXlarp++ - optional graphics libraries
echo Download Microsoft Agility and NVIDIA DLSS directly from their vendors?
echo See README.txt for license links. You can skip this and run LXlarp.exe.
choice /C YN /M "Download and verify the graphics libraries"
if errorlevel 2 goto launch
powershell.exe -NoProfile -File "%~dp0setup-runtime.ps1"
if errorlevel 1 (
  echo Setup failed. See README.txt for individual setup options.
  pause
  exit /b 1
)
:launch
start "" "%~dp0LXlarp.exe"
