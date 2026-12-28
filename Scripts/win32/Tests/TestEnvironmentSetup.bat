@echo off
setlocal enabledelayedexpansion

set VS_ENV=%1
set CMAKE_ENV=%2
set MONO_ENV=%3
set TARGET_PLATFORM=%4
set BUILD_CONFIG=%5

set AUTO_MODE=1

pushd "%~dp0"

call VisualStudioEnvironmentSetup.bat %VS_ENV%

popd

call "%~dp0\CmakeEnvironmentSetup.bat" %CMAKE_ENV%
call "%~dp0\MonoEnvironmentSetup.bat" %MONO_ENV%

if "%TARGET_PLATFORM%"=="--Windows" (
	call "%~dp0..\Setup_Win.bat" %BUILD_CONFIG% --auto
) else if "%TARGET_PLATFORM%"=="--WebGL" (
	call "%~dp0..\Setup_Web.bat" %BUILD_CONFIG% --auto
) else (
	echo Unknown target platform: %TARGET_PLATFORM%
	exit /b 1
)
