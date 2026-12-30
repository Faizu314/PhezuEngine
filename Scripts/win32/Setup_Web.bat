@echo off
setlocal enabledelayedexpansion
title Phezu Engine Installer

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting administrative privileges...
    powershell -Command "Start-Process '%~f0' -WorkingDirectory '%CD%' -Verb runAs"
    exit /b
)

echo Running as admin
cd /d "%~dp0\..\.."

if "%~1"=="--Release" (
    set BUILD_CONFIG=Release
) else if "%~1"=="--Debug" (
    set BUILD_CONFIG=Debug
) else if "%~1"=="" (
    set BUILD_CONFIG=Release
)
if /i "%~2"=="--auto" (
    set AUTO_MODE=1
) else (
    set AUTO_MODE=0
)

set "GENERATOR=Ninja"
set "CMAKE_MIN_VER=3.10"

call Scripts\win32\Helpers\SetupCmake.bat
call Scripts\win32\Helpers\SetupEmscriptenBuildSystem.bat

if exist "%CD%\Vendor\win32\temp" (
    rmdir /s /q "%CD%\Vendor\win32\temp"
)
echo Successfully setup the environment for PhezuEngine, proceeding to build and compile...

call Scripts\win32\Helpers\BuildEngineForWeb.bat

endlocal
pause
exit /b 0