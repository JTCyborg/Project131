@echo off
setlocal

rem Project131: commit and push only the DivMMC console log.
set "ROOT=%~dp0"
set "BRANCH=feature/divmmc-divide-esxdos"
set "LOG=%ROOT%divmmc_console.txt"

where git.exe >nul 2>&1
if errorlevel 1 (
    echo ERROR: Git was not found in PATH.
    pause
    exit /b 1
)

if not exist "%LOG%" (
    echo ERROR: Log file not found:
    echo "%LOG%"
    echo Run the emulator with Run-DivMMC.bat first.
    pause
    exit /b 1
)

echo Updating local branch from origin/%BRANCH%...
git -C "%ROOT%" pull --rebase origin "%BRANCH%"
if errorlevel 1 goto :error

echo.
echo Staging only divmmc_console.txt...
git -C "%ROOT%" add -- "divmmc_console.txt"
if errorlevel 1 goto :error

git -C "%ROOT%" diff --cached --quiet
if not errorlevel 1 (
    echo.
    echo No changes in divmmc_console.txt. Nothing to commit.
    pause
    exit /b 0
)

echo.
set /p "MESSAGE=Commit message [Update DivMMC console log]: "
if not defined MESSAGE set "MESSAGE=Update DivMMC console log"

git -C "%ROOT%" commit -m "%MESSAGE%"
if errorlevel 1 goto :error

echo.
echo Pushing to origin/%BRANCH%...
git -C "%ROOT%" push origin "HEAD:%BRANCH%"
if errorlevel 1 goto :error

echo.
echo SUCCESS: divmmc_console.txt committed and pushed.
pause
exit /b 0

:error
echo.
echo ERROR: Git operation failed. Review the message above.
echo No other project files were staged by this script.
pause
exit /b 1
