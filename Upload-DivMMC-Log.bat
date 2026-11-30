@echo off
setlocal

rem Project131: commit and push only the DivMMC console log.
set "BRANCH=feature/divmmc-divide-esxdos"
set "LOG=%~dp0divmmc_console.txt"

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

rem Append dot so the quoted directory does not end in a backslash.
pushd "%~dp0."
if errorlevel 1 (
    echo ERROR: Cannot enter the project directory.
    pause
    exit /b 1
)

echo Updating local branch from origin/%BRANCH%...
echo Git will temporarily preserve local tracked changes using autostash.
git pull --rebase --autostash origin "%BRANCH%"
if errorlevel 1 goto :error

echo.
echo Staging only divmmc_console.txt...
git add -- "divmmc_console.txt"
if errorlevel 1 goto :error

git diff --cached --quiet
if not errorlevel 1 (
    echo.
    echo No changes in divmmc_console.txt. Nothing to commit.
    popd
    pause
    exit /b 0
)

echo.
set /p "MESSAGE=Commit message [Update DivMMC console log]: "
if not defined MESSAGE set "MESSAGE=Update DivMMC console log"

git commit -m "%MESSAGE%"
if errorlevel 1 goto :error

echo.
echo Pushing to origin/%BRANCH%...
git push origin "HEAD:%BRANCH%"
if errorlevel 1 goto :error

echo.
echo SUCCESS: divmmc_console.txt committed and pushed.
popd
pause
exit /b 0

:error
echo.
echo ERROR: Git operation failed. Review the message above.
echo Only divmmc_console.txt was explicitly staged by this script.
echo If autostash reported a conflict, resolve it before retrying.
popd
pause
exit /b 1
