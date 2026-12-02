```bat
@echo off
setlocal EnableExtensions

rem Project131: synchronize the local branch with origin.
set "PROJECT_DIR=C:\Temp\trdos\131"
set "BRANCH=feature/divmmc-clean-rewrite"

echo.
echo ==========================================
echo   Project131 - Git synchronization
echo ==========================================
echo.

if not exist "%PROJECT_DIR%\.git\" (
    echo ERROR: Git repository not found:
    echo "%PROJECT_DIR%"
    echo.
    pause
    exit /b 1
)

where git >nul 2>nul
if errorlevel 1 (
    echo ERROR: Git was not found in PATH.
    echo Install Git for Windows or add git.exe to PATH.
    echo.
    pause
    exit /b 1
)

echo [1/4] Checking out branch: %BRANCH%
git -C "%PROJECT_DIR%" switch "%BRANCH%"
if errorlevel 1 goto :error

echo.
echo [2/4] Fetching origin...
git -C "%PROJECT_DIR%" fetch origin
if errorlevel 1 goto :error

echo.
echo [3/4] Updating local branch (rebase + autostash)...
git -C "%PROJECT_DIR%" pull --rebase --autostash origin "%BRANCH%"
if errorlevel 1 goto :error

echo.
echo [4/4] Final repository status:
git -C "%PROJECT_DIR%" status --short --branch
if errorlevel 1 goto :error

echo.
echo SUCCESS: Project131 is synchronized with origin/%BRANCH%.
echo.
pause
exit /b 0

:error
echo.
echo ERROR: Synchronization failed.
echo No local changes were intentionally discarded.
echo Check the Git error above. If a rebase is in progress, resolve
echo conflicts and run: git -C "%PROJECT_DIR%" rebase --continue
echo To cancel that rebase, run: git -C "%PROJECT_DIR%" rebase --abort
echo.
pause
exit /b 1
```