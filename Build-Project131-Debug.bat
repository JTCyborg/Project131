@echo off
setlocal
title Project131 - x86 Debug Build

rem Run from the repository root regardless of the caller's current directory.
cd /d "%~dp0"
if errorlevel 1 (
    echo [ERROR] Cannot enter the Project131 directory.
    pause
    exit /b 1
)

if not exist "%~dp0c32-rebuild-debug.cmd" (
    echo [ERROR] Build script not found:
    echo         "%~dp0c32-rebuild-debug.cmd"
    pause
    exit /b 1
)

echo ========================================
echo   Project131 - x86 Debug Build
echo ========================================
echo.

call "%~dp0c32-rebuild-debug.cmd"
set "BUILD_RC=%ERRORLEVEL%"

echo.
if "%BUILD_RC%"=="0" (
    echo [OK] Build completed successfully.
) else (
    echo [ERROR] Build failed with exit code %BUILD_RC%.
)

echo.
pause
exit /b %BUILD_RC%
