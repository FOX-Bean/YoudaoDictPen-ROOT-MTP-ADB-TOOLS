@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "GCCBIN="
if exist "toolchain\bin\gcc.exe" set "GCCBIN=%~dp0toolchain\bin\gcc.exe"
if not defined GCCBIN if exist "toolchain\w64devkit\bin\gcc.exe" set "GCCBIN=%~dp0toolchain\w64devkit\bin\gcc.exe"
if not defined GCCBIN (
    where gcc >nul 2>nul
    if not errorlevel 1 set "GCCBIN=gcc"
)
if not defined GCCBIN if exist "C:\w64devkit\bin\gcc.exe" set "GCCBIN=C:\w64devkit\bin\gcc.exe"
if not defined GCCBIN if exist "C:\msys64\mingw64\bin\gcc.exe" set "GCCBIN=C:\msys64\mingw64\bin\gcc.exe"
if not defined GCCBIN if exist "C:\MinGW\bin\gcc.exe" set "GCCBIN=C:\MinGW\bin\gcc.exe"
if not defined GCCBIN if exist "C:\TDM-GCC-64\bin\gcc.exe" set "GCCBIN=C:\TDM-GCC-64\bin\gcc.exe"
if defined GCCBIN goto :gcc
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSW%" goto :nocc
for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VSDIR=%%i"
if not defined VSDIR goto :nocc
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" goto :nocc
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if errorlevel 1 goto :nocc
cl /nologo /utf-8 /O2 /MT /Fe:mtp.exe /Isrc src\mtp_core.c src\mtp_adb.c src\mtp_text.c src\mtp_main.c
if errorlevel 1 goto :fail
echo BUILD OK: mtp.exe
exit /b 0

:gcc
set "GCCDIR="
for %%F in ("%GCCBIN%") do set "GCCDIR=%%~dpF"
if "%GCCDIR:~-1%"=="\" set "GCCDIR=%GCCDIR:~0,-1%"
set "PATH=%GCCDIR%;%PATH%"
"%GCCBIN%" -O2 -Wall -s -Isrc src\mtp_core.c src\mtp_adb.c src\mtp_text.c src\mtp_main.c -o mtp.exe
if errorlevel 1 goto :fail
echo BUILD OK: mtp.exe
exit /b 0

:fail
echo BUILD FAILED
exit /b 1

:nocc
echo No C compiler found.
echo Run this bat inside the package folder so it can use toolchain\bin\gcc.exe,
echo or install w64devkit / MSYS2 / TDM-GCC / VS Build Tools and run again.
exit /b 1
