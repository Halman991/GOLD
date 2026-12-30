@echo off
setlocal
title GOLD Bootstrap Builder
cd /d "%~dp0"
echo.
echo  ========================================
echo       GOLD Bootstrap Builder
echo  ========================================
echo.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio Installer was not found.
  pause
  exit /b 1
)
set "VSROOT="
for /f "tokens=*" %%i in ('"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%i"
if not defined VSROOT (
  echo No Visual Studio C++ toolchain was found.
  pause
  exit /b 1
)
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64
if errorlevel 1 exit /b 1
if not exist bin mkdir bin

echo [1/5] Creating GOLD file icons...
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\make-icons.ps1
if errorlevel 1 goto failed

echo [2/5] Compiling GOLD bootstrap...
cl /nologo /std:c++17 /O2 /MT /EHsc /Fo:bin\ src\gold.cpp /Fe:bin\gold.exe
if errorlevel 1 goto failed
if exist bin\gold.obj del /q bin\gold.obj

echo [3/5] Compiling the native Windows uninstaller...
cl /nologo /std:c++17 /O2 /MT /EHsc /Fo:bin\\ src\\uninstaller.cpp /Fe:bin\\uninstall.exe /link /SUBSYSTEM:WINDOWS shell32.lib advapi32.lib user32.lib
if errorlevel 1 goto failed
if exist bin\\uninstaller.obj del /q bin\\uninstaller.obj

echo [4/5] Compiling the native Windows setup wizard...
cl /nologo /std:c++17 /O2 /MT /EHsc /Fo:bin\ src\installer.cpp /Fe:bin\goldsetup.exe /link /SUBSYSTEM:WINDOWS shell32.lib ole32.lib advapi32.lib user32.lib gdi32.lib urlmon.lib
if errorlevel 1 goto failed
if exist bin\installer.obj del /q bin\installer.obj

echo [5/5] Running GOLD tests...
bin\gold.exe Test
if errorlevel 1 goto failed

echo.
echo GOLD bootstrap, setup wizard, and tests built successfully.
echo Run bin\goldsetup.exe to open the graphical installer.
pause
exit /b 0

:failed
echo.
echo BUILD FAILED. Read the compiler output above.
pause
exit /b 1