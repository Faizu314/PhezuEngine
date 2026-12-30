set PACKAGE=cmake
set "OUTPUT_DIR=%CD%\Vendor\win32\temp\cmake"

set CMAKE_LINK="https://github.com/Kitware/CMake/releases/download/v4.3.0/cmake-4.3.0-windows-x86_64.msi"

powershell -NoProfile -ExecutionPolicy Bypass -File Scripts\win32\Helpers\CheckCmakeVersion.ps1 %CMAKE_MIN_VER%

if %ERRORLEVEL% neq 0 (
    echo Did not find a valid system cmake installation.

    set "CMAKE_COMMAND=%CD%\Vendor\win32\cmake\bin\cmake.exe"

    if not exist "Vendor\win32\cmake\.installed" (
        echo Did not find internal cmake installation.    
        goto :InstallCmakeInternally
    ) else if not exist "Vendor\win32\cmake\bin\cmake.exe" (
        echo Invalid internal cmake installation.
        goto :InstallCmakeInternally
    ) else (
        "%CD%\Vendor\win32\cmake\bin\cmake.exe" --version

        if !ERRORLEVEL! neq 0 (
            echo Invalid internal cmake installation.
            goto :InstallCmakeInternally
        )
    )
) else (
    echo Valid Cmake system installation found.

    set "CMAKE_COMMAND=cmake"
)

exit /b 0

:InstallCmakeInternally
if exist "Vendor\win32\cmake" (
    rmdir /s /q "Vendor\win32\cmake"
)
if exist "%OUTPUT_DIR%\extract" (
    rmdir /s /q "%OUTPUT_DIR%\extract"
)

call Scripts\win32\Helpers\ValidateContinuation.bat "Enter Y to continue with Cmake installation: "

if not exist "%OUTPUT_DIR%" (
    mkdir "%OUTPUT_DIR%"
)

call Scripts\win32\Helpers\Downloader.bat %PACKAGE% "%CMAKE_LINK%" "%OUTPUT_DIR%\cmake-4.3.0-rc2-windows-x86_64.msi"
call Scripts\win32\Helpers\CmakeInstaller.bat "%CD%" "%OUTPUT_DIR%\cmake-4.3.0-rc2-windows-x86_64.msi" "%OUTPUT_DIR%\extract"

if !ERRORLEVEL! neq 0 (
    echo Error installing Cmake. %ERRORLEVEL%
    pause
    exit 1
)
echo Successfully installed Cmake at "%CD%\Vendor\win32\cmake"

echo Using CMake command: %CMAKE_COMMAND%

exit /b 0