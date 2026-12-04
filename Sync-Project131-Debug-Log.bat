@echo off
setlocal
title Project131 - Sync Debug Log to GitHub

rem The emulator writes its diagnostic output to divmmc_console.txt.
rem Reuse the established uploader, which splits large logs into readable
rem sub-1-MiB text parts, commits only the log files, and pushes the branch.

cd /d "%~dp0"
if errorlevel 1 (
    echo [ERROR] Cannot enter the Project131 directory.
    pause
    exit /b 1
)

if not exist "%~dp0Upload-DivMMC-Log.bat" (
    echo [ERROR] Upload-DivMMC-Log.bat was not found.
    pause
    exit /b 1
)

call "%~dp0Upload-DivMMC-Log.bat"
exit /b %ERRORLEVEL%
