@echo off
REM Mini Search Engine - Windows build (double-click this file)
REM Builds two programs:
REM   search_engine.exe  = console menu   (from main.cpp)
REM   search_server.exe  = website server (from server.cpp)
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 (
    echo.
    echo g++ was not found.
    echo Install w64devkit from https://github.com/skeeto/w64devkit/releases
    echo and add its "bin" folder to PATH. See README.md section 1.
    pause
    exit /b 1
)
echo Building console program...
g++ -O2 -o search_engine.exe main.cpp -static
if errorlevel 1 goto failed
echo Building website server... this takes about 20-40 seconds.
g++ -std=c++11 -O2 -o search_server.exe server.cpp -lws2_32 -static
if errorlevel 1 goto failed
echo.
echo Build done! Now run run_console.bat or run_website.bat
pause
exit /b 0
:failed
echo.
echo Build FAILED. Read the error above.
pause
exit /b 1
