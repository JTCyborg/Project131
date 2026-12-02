@echo off
setlocal

rem Project131: commit the DivMMC console log and readable sub-1MB parts.
rem GitHub's file viewer/API may omit the content of files larger than 1 MB.
set "BRANCH=feature/divmmc-clean-rewrite"
set "LOG=%~dp0divmmc_console.txt"
set "DIVMMC_LOG=%LOG%"
set "DIVMMC_DIR=%~dp0"

where git.exe >nul 2>&1
if errorlevel 1 (
    echo ERROR: Git was not found in PATH.
    pause
    exit /b 1
)

where powershell.exe >nul 2>&1
if errorlevel 1 (
    echo ERROR: Windows PowerShell was not found in PATH.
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
echo Splitting divmmc_console.txt into UTF-8 text parts (700 KiB maximum)...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $src=$env:DIVMMC_LOG; $dir=$env:DIVMMC_DIR; $enc=New-Object System.Text.UTF8Encoding($false); Get-ChildItem -LiteralPath $dir -Filter 'divmmc_console.part*.txt' -ErrorAction SilentlyContinue | Remove-Item -Force; $part=1; $size=0; $lines=New-Object 'System.Collections.Generic.List[string]'; foreach($line in [System.IO.File]::ReadLines($src)){ $n=$enc.GetByteCount($line)+2; if($size -gt 0 -and ($size+$n) -gt (700*1024)){ $name=('divmmc_console.part{0:D3}.txt' -f $part); [System.IO.File]::WriteAllLines([System.IO.Path]::Combine($dir,$name),$lines,$enc); Write-Host ('Created {0}: {1:N0} bytes' -f $name,$size); $part++; $lines.Clear(); $size=0 }; $lines.Add($line); $size+=$n }; if($lines.Count -gt 0){ $name=('divmmc_console.part{0:D3}.txt' -f $part); [System.IO.File]::WriteAllLines([System.IO.Path]::Combine($dir,$name),$lines,$enc); Write-Host ('Created {0}: {1:N0} bytes' -f $name,$size) }; if($part -eq 1 -and $lines.Count -eq 0){ throw 'The log is empty.' }"
if errorlevel 1 goto :error

echo.
echo Staging the original log and its readable parts...
git add -- "divmmc_console.txt" "divmmc_console.part*.txt"
if errorlevel 1 goto :error

git diff --cached --quiet
if not errorlevel 1 (
    echo.
    echo No changes in the DivMMC log or its parts. Nothing to commit.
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
echo Pushing log and parts to origin/%BRANCH%...
git push origin "HEAD:%BRANCH%"
if errorlevel 1 goto :error

echo.
echo SUCCESS: DivMMC log and sub-1MB parts committed and pushed.
echo The assistant can read divmmc_console.part001.txt, part002.txt, etc.
popd
pause
exit /b 0

:error
echo.
echo ERROR: Git or log-splitting operation failed. Review the message above.
echo Only divmmc_console.txt and divmmc_console.part*.txt were explicitly staged.
echo If autostash reported a conflict, resolve it before retrying.
popd
pause
exit /b 1
