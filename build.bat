@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem ============================================================
rem  PUBG Server Switcher - build script
rem  Requires: Visual Studio 2022 Build Tools (MSVC v143) or VS 2022
rem            + Windows 10/11 SDK
rem  Just run build.bat from a normal cmd; it locates vcvars64 via
rem  vswhere automatically.
rem ============================================================

where cl >nul 2>nul
if not errorlevel 1 goto build

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_cl

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL goto no_cl
if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" goto no_cl
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul

where cl >nul 2>nul
if errorlevel 1 goto no_cl

:build
rc /nologo /fo app.res app.rc
if errorlevel 1 goto fail

cl /nologo /utf-8 /O2 /MT /EHsc /W3 main.cpp app.res /Fe:"PUBG-Switch.exe" ^
   /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'"
if errorlevel 1 goto fail

echo BUILD OK -^> PUBG-Switch.exe
exit /b 0

:no_cl
echo [ERROR] MSVC compiler (cl.exe) not found.
echo         Install "Visual Studio 2022 Build Tools" with the
echo         "Desktop development with C++" workload, or run this
echo         script from the "x64 Native Tools Command Prompt for VS 2022".
exit /b 1

:fail
echo BUILD FAILED
exit /b 1
