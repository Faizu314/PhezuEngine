if not exist "Build/Web" (
    mkdir "Build/Web"
)
cd "Build/Web"

set "CONFIG_ARGS=-DCMAKE_BUILD_TYPE=%BUILD_CONFIG%"

echo Using generator: %GENERATOR% and config args: %CONFIG_ARGS%
call emcmake "%CMAKE_COMMAND%" ../.. -G "%GENERATOR%" "%CONFIG_ARGS%"

if %ERRORLEVEL% neq 0 (
    echo Failed to generate build system files.

    pause
    exit 1
)

"%CMAKE_COMMAND%" --build . --config %BUILD_CONFIG%

if %ERRORLEVEL% neq 0 (
    echo Build failed. Please check the errors above.
    pause
    exit 1
)