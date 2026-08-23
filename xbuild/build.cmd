@echo on
set XBUILD_ROOT=%~dp0
set XPROJECT_ROOT=%XBUILD_ROOT%..
set XTARGET_NAME=%1
if "%XTARGET_NAME%"=="" set XTARGET_NAME=tinylas
set XBUILD_PLATFORM=win64-amd64

cd /d %XBUILD_ROOT%
mkdir %XBUILD_PLATFORM%\build
mkdir %XBUILD_PLATFORM%\install
del /f /s /q "%XBUILD_PLATFORM%\build\*"
del /f /s /q "%XBUILD_PLATFORM%\install\*"

cmake -S %XPROJECT_ROOT% -B %XBUILD_PLATFORM%\build
if %ERRORLEVEL% neq 0 (
    echo "project cmake configure error!"
    exit /b 1
)

cmake --build %XBUILD_PLATFORM%\build --target install --config RelWithDebInfo
if %ERRORLEVEL% neq 0 (
    echo "project build error!"
    exit /b 1
)

cd /d %XBUILD_ROOT%\%XBUILD_PLATFORM%
tar -zcf %XTARGET_NAME%.tar.gz install
if %ERRORLEVEL% neq 0 (
    echo "project pack error!"
    exit /b 1
)
echo "project build success."
dir install\bin
dir install\lib
exit /b 0
