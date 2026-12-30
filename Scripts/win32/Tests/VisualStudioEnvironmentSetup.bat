set VS_ENV=%1

echo "Setting up Visual Studio Environment: %VS_ENV%"

echo Removing Community and Professional Visual Studio Installations...
call VsRemove.bat "Microsoft.VisualStudio.Product.Community"
call VsRemove.bat "Microsoft.VisualStudio.Product.Professional"

if "%VS_ENV%"=="--no_vs" (
	
	echo Uninstalling Visual Studio Build Tools...
	call VsRemove.bat "Microsoft.VisualStudio.Product.BuildTools"

	echo Uninstalling Visual Studio Enterprise IDE...
	call VsRemove.bat "Microsoft.VisualStudio.Product.Enterprise"

) else if "%VS_ENV%"=="--ide_full" (

	echo Uninstalling Visual Studio Build Tools...
	call VsRemove.bat "Microsoft.VisualStudio.Product.BuildTools"

) else if "%VS_ENV%"=="--ide_partial" (

	echo Uninstalling Visual Studio Build Tools...
	call VsRemove.bat "Microsoft.VisualStudio.Product.BuildTools"
	echo Uninstalling workload: Microsoft.VisualStudio.Workload.NativeDesktop of Visual Studio IDE...
	call VsRemove.bat "Microsoft.VisualStudio.Product.Enterprise" "Microsoft.VisualStudio.Workload.NativeDesktop"

) else if "%VS_ENV%"=="--bt_full" (

	echo Installing all required Visual Studio Build Tools...
	mkdir "%~dp0..\..\..\Vendor\win32\temp"
	call ..\Helpers\Downloader.bat vs-build-system "https://aka.ms/vs/stable/vs_BuildTools.exe" "%~dp0..\..\..\Vendor\win32\temp\vs_BuildTools.exe"
	call ..\Helpers\VisualStudioBuildToolsInstaller.bat "%~dp0..\..\..\Vendor\win32\temp\vs_BuildTools.exe"

	echo Uninstalling Visual Studio Enterprise IDE...
	call VsRemove.bat "Microsoft.VisualStudio.Product.Enterprise"

) else if "%VS_ENV%"=="--bt_partial" (

	echo Installing all required Visual Studio Build Tools...
	mkdir "%~dp0..\..\..\Vendor\win32\temp"
	call ..\Helpers\Downloader.bat vs-build-system "https://aka.ms/vs/stable/vs_BuildTools.exe" "%~dp0..\..\..\Vendor\win32\temp\vs_BuildTools.exe"
	call ..\Helpers\VisualStudioBuildToolsInstaller.bat "%~dp0..\..\..\Vendor\win32\temp\vs_BuildTools.exe"

	echo Uninstalling Visual Studio Enterprise IDE...
	call VsRemove.bat "Microsoft.VisualStudio.Product.Enterprise"
	echo Uninstalling workload: Microsoft.VisualStudio.Workload.VCTools of Visual Studio Build Tools...
	call VsRemove.bat "Microsoft.VisualStudio.Product.BuildTools" "Microsoft.VisualStudio.Workload.VCTools"

)

echo Visual Studio Environment Setup Complete

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

echo ===== Visual Studio state for %VS_ENV% =====

if not exist "%VSWHERE%" (
	echo vswhere not found
	exit /b 0
)

echo --- Installed products:
"%VSWHERE%" -all -prerelease -products * -property productId

echo --- Versions:
"%VSWHERE%" -all -prerelease -products * -property installationVersion

echo --- IDE C++ workload, NativeDesktop, found in:
"%VSWHERE%" -all -prerelease -products * -requires Microsoft.VisualStudio.Workload.NativeDesktop -property installationPath

echo --- Build Tools C++ workload, VCTools, found in:
"%VSWHERE%" -all -prerelease -products * -requires Microsoft.VisualStudio.Workload.VCTools -property installationPath

echo ============================================

exit /b 0