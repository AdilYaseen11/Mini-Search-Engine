@echo off
REM Mini Search Engine - starts the C++ server and opens the web page
cd /d "%~dp0"
if not exist search_server.exe call build.bat
if not exist search_server.exe exit /b 1
REM Close an older copy of this server, or the browser would show the old page
taskkill /im search_server.exe /f >nul 2>nul
start "" powershell -NoProfile -WindowStyle Hidden -Command "Start-Sleep -Seconds 2; Start-Process 'http://127.0.0.1:8080'"
echo To stop the server, close this window or press Ctrl+C.
search_server.exe
pause
