@echo off
setlocal EnableExtensions
title Project131 - Git synchronization

set "PROJECT_DIR=%~dp0"
for %%I in ("%PROJECT_DIR%.") do set "PROJECT_DIR=%%~fI"
set "BRANCH=feature/divmmc-clean-rewrite"
set "STASH_SHA="

echo.
echo ==========================================
echo   Project131 - Git synchronization
echo ==========================================
echo Repository: "%PROJECT_DIR%"
echo Branch:     %BRANCH%
echo.

if not exist "%PROJECT_DIR%\.git" (
    echo [ERROR] Git repository not found: "%PROJECT_DIR%"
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
    goto :error
)
if exist "%PROJECT_DIR%\.git\MERGE_HEAD" goto :unfinished
if exist "%PROJECT_DIR%\.git\rebase-merge" goto :unfinished
if exist "%PROJECT_DIR%\.git\rebase-apply" goto :unfinished

echo [1/4] Fetching origin...
git -C "%PROJECT_DIR%" fetch origin
if errorlevel 1 goto :error

for /f "delims=" %%L in ('git -C "%PROJECT_DIR%" rev-parse HEAD') do set "LOCAL_SHA=%%L"
for /f "delims=" %%R in ('git -C "%PROJECT_DIR%" rev-parse "origin/%BRANCH%"') do set "REMOTE_SHA=%%R"
if "%LOCAL_SHA%"=="%REMOTE_SHA%" (
    echo [OK] Local branch already matches origin/%BRANCH%.
    echo Local modifications were not changed.
    git -C "%PROJECT_DIR%" status --short --branch
    pause
    exit /b 0
)

git -C "%PROJECT_DIR%" merge-base --is-ancestor HEAD "origin/%BRANCH%"
if errorlevel 1 (
    echo [ERROR] Local and remote histories have diverged, or local commits are ahead.
    echo No files were changed. Manual history review is required.
    goto :error
)

echo.
echo [2/4] Checking local changes...
git -C "%PROJECT_DIR%" status --short
set "DIRTY="
for /f "delims=" %%S in ('git -C "%PROJECT_DIR%" status --porcelain') do set "DIRTY=1"
if defined DIRTY call :make_safety_stash
if errorlevel 1 goto :error

echo.
echo [3/4] Fast-forwarding local branch...
git -C "%PROJECT_DIR%" merge --ff-only "origin/%BRANCH%"
if errorlevel 1 goto :restore_after_failed_merge

if defined STASH_SHA (
    echo.
    echo [4/4] Restoring local changes from safety stash...
    git -C "%PROJECT_DIR%" stash apply --index "%STASH_SHA%"
    if errorlevel 1 goto :stash_kept
    echo [INFO] Safety backup retained in Git stash:
    echo %STASH_SHA%
) else (
    echo [4/4] No local changes needed restoration.
)

echo.
git -C "%PROJECT_DIR%" status --short --branch
echo.
echo [OK] Synchronization completed.
pause
exit /b 0

:make_safety_stash
echo.
echo [INFO] Saving tracked, staged, unstaged and untracked changes.
echo [INFO] Ignored build outputs are not included.
set "OLD_STASH="
set "NEW_STASH="
for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "OLD_STASH=%%P"
git -C "%PROJECT_DIR%" stash push --include-untracked -m "Project131 auto-sync safety backup"
if errorlevel 1 exit /b 1
for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "NEW_STASH=%%P"
if not defined NEW_STASH (
    echo [ERROR] Git did not create the safety stash.
    exit /b 1
)
if "%NEW_STASH%"=="%OLD_STASH%" (
    echo [ERROR] Git stash reference did not change; refusing to continue.
    exit /b 1
)
set "STASH_SHA=%NEW_STASH%"
exit /b 0

:restore_after_failed_merge
if defined STASH_SHA (
    echo [WARNING] Fast-forward failed. Restoring the saved local changes.
    git -C "%PROJECT_DIR%" stash apply --index "%STASH_SHA%"
    if errorlevel 1 goto :stash_kept
    echo [INFO] Safety backup retained in Git stash:
    echo %STASH_SHA%
)
goto :error

:stash_kept
echo.
echo [IMPORTANT] Local changes could not be fully restored automatically.
echo The safety backup remains in Git stash:
echo %STASH_SHA%
echo Do not run git stash drop or git clean.
goto :error

:unfinished
echo [ERROR] An unfinished merge or rebase exists. Resolve it first.
goto :error

:error
echo.
echo [ERROR] Synchronization stopped. Review the messages above.
pause
exit /b 1
