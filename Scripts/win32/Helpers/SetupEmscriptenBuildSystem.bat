set PACKAGE=emsdk
set EMSCRIPTEN_VERSION=6.0.11
set NINJA_PACKAGE=ninja-1.13.2-64bit
set EMSCRIPTEN_LINK=https://github.com/emscripten-core/emsdk/archive/refs/tags/%EMSCRIPTEN_VERSION%.zip
set EMSCRIPTEN_PYTHON_LINK=https://storage.googleapis.com/webassembly/emscripten-releases-builds/deps/python-3.13.3-0-win-amd64.zip
set "EMSCRIPTEN_DIR=%CD%\Vendor\win32\emsdk"
set "OUTPUT_DIR=%CD%\Vendor\win32\temp\emsdk"

if exist "%EMSCRIPTEN_DIR%\.installed" (
    call "%EMSCRIPTEN_DIR%\emsdk_env.bat"
    
    where emcmake >nul 2>&1
    if !ERRORLEVEL! neq 0 goto :invalid_emscripten_installation
    where ninja >nul 2>&1
    if !ERRORLEVEL! neq 0 goto :invalid_emscripten_installation

    echo Emscripten already installed

    goto :activate_environment
)

:invalid_emscripten_installation
echo "Invalid emscripten installation found, deleting it..."
rmdir /s /q "%EMSCRIPTEN_DIR%"

call Scripts\win32\Helpers\ValidateContinuation.bat "Enter Y to continue with Emscripten installation: "

if exist "%OUTPUT_DIR%" rmdir /s /q "%OUTPUT_DIR%"
if exist "%EMSCRIPTEN_DIR%" rmdir /s /q "%EMSCRIPTEN_DIR%"
mkdir "%OUTPUT_DIR%\python"
mkdir "%EMSCRIPTEN_DIR%"

call Scripts\win32\Helpers\Downloader.bat %PACKAGE% "%EMSCRIPTEN_LINK%" "%OUTPUT_DIR%\emsdk.zip"
call Scripts\win32\Helpers\Downloader.bat emsdk-python "%EMSCRIPTEN_PYTHON_LINK%" "%OUTPUT_DIR%\python.zip"

echo Extracting emsdk
"%SystemRoot%\System32\tar.exe" -xf "%OUTPUT_DIR%\emsdk.zip" -C "%EMSCRIPTEN_DIR%" --strip-components=1
if %ERRORLEVEL% neq 0 goto :install_failed

:: emsdk needs a bootstrap python installation which it uses to install its own python
:: Not depending on already installed python on host system because it is more complex then just downloading a copy

"%SystemRoot%\System32\tar.exe" -xf "%OUTPUT_DIR%\python.zip" -C "%OUTPUT_DIR%\python"
if %ERRORLEVEL% neq 0 goto :install_failed

setlocal
set "PATH=%OUTPUT_DIR%\python;%PATH%"
set PYTHONHOME=
set PYTHONPATH=

echo Installing Emscripten %EMSCRIPTEN_VERSION% and Ninja, this can take a while...
call "%EMSCRIPTEN_DIR%\emsdk.bat" install %EMSCRIPTEN_VERSION% %NINJA_PACKAGE%
if %ERRORLEVEL% neq 0 goto :install_failed

call "%EMSCRIPTEN_DIR%\emsdk.bat" activate %EMSCRIPTEN_VERSION% %NINJA_PACKAGE%
if %ERRORLEVEL% neq 0 goto :install_failed
endlocal

type nul > "%EMSCRIPTEN_DIR%\.installed"
rmdir /s /q "%OUTPUT_DIR%"
echo Successfully installed Emscripten at "%EMSCRIPTEN_DIR%"

:activate_environment
call "%EMSCRIPTEN_DIR%\emsdk_env.bat"

where emcmake >nul 2>&1
if %ERRORLEVEL% neq 0 goto :environment_failed
where ninja >nul 2>&1
if %ERRORLEVEL% neq 0 goto :environment_failed

exit /b 0

:install_failed
echo Error installing Emscripten.
pause
exit 1

:environment_failed
echo Error: emcmake or ninja is missing from the Emscripten environment. Delete "%EMSCRIPTEN_DIR%" and run the setup again.
pause
exit 1
