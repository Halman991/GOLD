@echo off
setlocal
cd /d "%~dp0"
if not exist "bin\goldsetup.exe" (
  echo GOLD Setup Wizard is missing.
  echo Run buildgold.bat first to build the installer.
  pause
  exit /b 1
)
start "" "%~dp0bin\goldsetup.exe"