@echo off
setlocal EnableExtensions
title Project131 - Update and Build

rem Always operate from the directory containing this script.
cd /d "%~dp0"
if errorlevel 1 (
    echo [ERROR] Cannot enter the Project131 directory.
    pause
    exit /b 1
)

set "EXPECTED_BRANCH=feature/divmmc-divide-esxdos"

where git.exe >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Git was not found in PATH.
    pause
    exit /b 1
)

if not exist ".git" (
    echo [ERROR] This directory is not a Git working tree:
    echo "%CD%"
    pause
    exit /b 1
)

for /f "delims=" %%B in ('git branch --show-current') do set "CURRENT_BRANCH=%%B"
if not "%CURRENT_BRANCH%"=="%EXPECTED_BRANCH%" (
    echo [ERROR] Wrong Git branch.
    echo Current : "%CURRENT_BRANCH%"
    echo Required: "%EXPECTED_BRANCH%"
    echo Switch to the required branch before running this script.
    pause
    exit /b 1
)

echo ========================================
echo   Project131 - Git Synchronization
echo ========================================
echo Branch: %EXPECTED_BRANCH%
echo.

echo [1/2] Fetching changes from origin...
git fetch origin
if errorlevel 1 goto :git_error

echo.
echo [2/2] Updating local branch...
echo Local tracked changes are protected with Git autostash.
git pull --rebase --autostash origin "%EXPECTED_BRANCH%"
if errorlevel 1 goto :git_error

echo.
echo ========================================
echo   Starting x86 Debug build
echo ========================================
echo.

if not exist "%~dp0Build-Project131-Debug.bat" (
    echo [ERROR] Build-Project131-Debug.bat was not found.
    pause
    exit /b 1
)

call "%~dp0Build-Project131-Debug.bat"
set "BUILD_RC=%ERRORLEVEL%"

echo.
if "%BUILD_RC%"=="0" (
    echo [OK] Project131 update and build completed.
) else (
    echo [ERROR] Build script returned exit code %BUILD_RC%.
)
pause
exit /b %BUILD_RC%

:git_error
echo.
echo [ERROR] Git synchronization failed.
echo Check the Git message above. If a rebase conflict occurred,
echo resolve it before running this script again.
pause
exit /b 1
