set "PACKAGE=%~1"
set "DOWNLOAD_LINK=%~2"
set "OUTPUT_PATH=%~3"

:loop_start

echo Downloading %PACKAGE% from the following link: %DOWNLOAD_LINK%

curl -f -L -C - "%DOWNLOAD_LINK%" -o "%OUTPUT_PATH%" -w "%%{http_code}" > "%OUTPUT_PATH%.status"
set "CURL_ERROR=%ERRORLEVEL%"

set "HTTP_STATUS="
set /p HTTP_STATUS=<"%OUTPUT_PATH%.status"
del "%OUTPUT_PATH%.status"

if %CURL_ERROR%==0 goto :download_complete

if "%HTTP_STATUS%"=="404" goto :link_unavailable
if "%HTTP_STATUS%"=="410" goto :link_unavailable

if %CURL_ERROR%==33 (
    echo Unable to resume the download of %PACKAGE%, starting it again.
    del "%OUTPUT_PATH%"
    goto :loop_start
)

echo Error: Something went wrong while downloading %PACKAGE%. Curl error: %CURL_ERROR%, HTTP status: %HTTP_STATUS%
echo Retrying download...
goto :loop_start

:link_unavailable
echo Error: Could not download %PACKAGE%, the link is no longer available: "%DOWNLOAD_LINK%"
pause
exit 1

:download_complete
echo Successfully downloaded %PACKAGE%.

exit /b 0