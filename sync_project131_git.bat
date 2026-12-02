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
if exist "%PROJECT_DIR%\.git\MERGE_HEAD" (
    echo [ERROR] An unfinished merge exists. Resolve it before synchronization.
    goto :error
)
if exist "%PROJECT_DIR%\.git\rebase-merge" (
    echo [ERROR] An unfinished rebase exists. Resolve it before synchronization.
    goto :error
)
if exist "%PROJECT_DIR%\.git\rebase-apply" (
    echo [ERROR] An unfinished rebase exists. Resolve it before synchronization.
    goto :error
)

echo [1/4] Fetching origin...
git -C "%PROJECT_DIR%" fetch origin
if errorlevel 1 goto :error

for /f "delims=" %%L in ('git -C "%PROJECT_DIR%" rev-parse HEAD') do set "LOCAL_SHA=%%L"
for /f "delims=" %%R in ('git -C "%PROJECT_DIR%" rev-parse "origin/%BRANCH%"') do set "REMOTE_SHA=%%R"
if "%LOCAL_SHA%"=="%REMOTE_SHA%" (
    echo [OK] Local branch already matches origin/%BRANCH%.
    echo No working files were changed. Local modifications are left untouched.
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
git -C "%PROJECT_DIR%" status --porcelain > "%TEMP%\p131_git_status_%RANDOM%.tmp"
for %%F in ("%TEMP%\p131_git_status_%RANDOM%.tmp") do rem status is checked below
del /q "%TEMP%\p131_git_status_%RANDOM%.tmp" 2>nul

set "DIRTY="
for /f "delims=" %%S in ('git -C "%PROJECT_DIR%" status --porcelain') do set "DIRTY=1"
if defined DIRTY (
    echo.
    echo [INFO] Saving tracked, staged, unstaged and untracked changes in Git stash.
    echo [INFO] Ignored build outputs are not included.
    for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "OLD_STASH=%%P"
    git -C "%PROJECT_DIR%" stash push --include-untracked -m "Project131 auto-sync safety backup"
    if errorlevel 1 goto :error
    for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "NEW_STASH=%%P"
    if not defined NEW_STASH goto :error
    if "%NEW_STASH%"=="%OLD_STASH%" (
        echo [ERROR] Git did not create the safety stash. Stopping.
        goto :error
    )
    set "STASH_SHA=%NEW_STASH%"
)

echo.
echo [3/4] Fast-forwarding local branch...
git -C "%PROJECT_DIR%" merge --ff-only "origin/%BRANCH%"
if errorlevel 1 goto :restore_stash

if defined STASH_SHA (
    echo.
    echo [4/4] Restoring local changes from safety stash...
    git -C "%PROJECT_DIR%" stash apply --index "%STASH_SHA%"
    if errorlevel 1 goto :stash_kept
    for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "TOP_STASH=%%P"
    if "%TOP_STASH%"=="%STASH_SHA%" (
        git -C "%PROJECT_DIR%" stash drop stash@{0}
        if errorlevel 1 echo [WARNING] Changes restored, but the backup stash was not dropped.
    ) else (
        echo [WARNING] Backup stash retained because another stash is now on top.
    )
) else (
    echo [4/4] No local changes needed restoration.
)

echo.
git -C "%PROJECT_DIR%" status --short --branch
echo.
echo [OK] Synchronization completed. Local changes were restored if a stash was needed.
pause
exit /b 0

:restore_stash
if defined STASH_SHA (
    echo [WARNING] Fast-forward failed. Attempting to restore the saved local changes.
    git -C "%PROJECT_DIR%" stash apply --index "%STASH_SHA%"
    if errorlevel 1 goto :stash_kept
    for /f "delims=" %%P in ('git -C "%PROJECT_DIR%" rev-parse -q --verify refs/stash 2^>nul') do set "TOP_STASH=%%P"
    if "%TOP_STASH%"=="%STASH_SHA%" git -C "%PROJECT_DIR%" stash drop stash@{0}
)
goto :error

:stash_kept
echo.
echo [IMPORTANT] Local changes could not be fully restored automatically.
echo The complete safety backup remains in Git stash:
echo %STASH_SHA%
echo Do not run git stash drop or git clean.
echo Resolve the reported conflicts, then restore from this stash.

:error
echo.
echo [ERROR] Synchronization stopped. Review the messages above.
pause
exit /b 1
