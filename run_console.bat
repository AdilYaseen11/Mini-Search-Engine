@echo off
REM Mini Search Engine - console menu
cd /d "%~dp0"
if not exist search_engine.exe call build.bat
if not exist search_engine.exe exit /b 1
search_engine.exe
pause
