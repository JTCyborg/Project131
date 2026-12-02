@echo off
setlocal EnableExtensions
title Project131 - Git synchronization

rem Always operate on this repository, regardless of the caller's directory.
set "PROJECT_DIR=%~dp0"
for %%I in ("%PROJECT_DIR%.") do set "PROJECT_DIR=%%~fI"
set "BRANCH=feature/divmmc-clean-rewrite"

echo.
echo ==========================================
echo   Project131 - Git synchronization
echo ==========================================
echo Repository: "%PROJECT_DIR%"
echo Branch:     %BRANCH%
echo.

if not exist "%PROJECT_DIR%\.git\" (
    echo [ERROR] Git repository not found:
    echo         "%PROJECT_DIR%"
    goto :error
)

where git.exe >nul 2>nul
if errorlevel 1 (
    echo [ERROR] git.exe was not found in PATH.
    goto :error
)

for /f "delims=" %%B in ('git -C "%PROJECT_DIR%" branch --show-current 2^>nul') do set "CURRENT_BRANCH=%%B"
if not "%CURRENT_BRANCH%"=="%BRANCH%" (
    echo [ERROR] Current branch is "%CURRENT_BRANCH%", expected "%BRANCH%".
    echo Switch branches manually after preserving local changes.
    goto :error
)

rem Never stash, reset, clean, or rebase the user's local work automatically.
git -C "%PROJECT_DIR%" status --short
set "DIRTY="
for /f "delims=" %%S in ('git -C "%PROJECT_DIR%" status --porcelain') do set "DIRTY=1"
if defined DIRTY (
    echo.
    echo [ERROR] Working tree is not clean.
    echo Preserve or commit the listed local changes before synchronizing.
    goto :error
)

echo.
echo [1/3] Fetching origin...
git -C "%PROJECT_DIR%" fetch origin
if errorlevel 1 goto :error

echo.
echo [2/3] Fast-forwarding %BRANCH%...
git -C "%PROJECT_DIR%" pull --ff-only origin "%BRANCH%"
if errorlevel 1 (
    echo [ERROR] Fast-forward was not possible. No local changes were discarded.
    goto :error
)

echo.
echo [3/3] Verifying synchronization...
for /f "delims=" %%L in ('git -C "%PROJECT_DIR%" rev-parse HEAD') do set "LOCAL_SHA=%%L"
for /f "delims=" %%R in ('git -C "%PROJECT_DIR%" rev-parse "origin/%BRANCH%"') do set "REMOTE_SHA=%%R"
if not "%LOCAL_SHA%"=="%REMOTE_SHA%" (
    echo [ERROR] Local and remote commit IDs still differ.
    goto :error
)

git -C "%PROJECT_DIR%" status --short --branch
if errorlevel 1 goto :error

echo.
echo [OK] Local HEAD matches origin/%BRANCH%.
echo [OK] Working tree was clean before synchronization.
echo.
pause
exit /b 0

:error
echo.
echo [ERROR] Synchronization stopped. No reset, clean, stash, or rebase was run.
echo Review the status above and preserve local files before retrying.
echo.
pause
exit /b 1
