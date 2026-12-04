@echo off
setlocal

rem Project131: commit the DivIDE console log and readable sub-1MB parts.
rem The original log is kept; UTF-8 parts are limited to 700 KiB.
rem No automatic pull/rebase: local emulator settings and other files stay untouched.

set "BRANCH=feature/divmmc-divide-esxdos"
set "LOG=%~dp0divide_console.txt"
set "DIVIDE_LOG=%LOG%"
set "DIVIDE_DIR=%~dp0"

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
    echo Run the emulator with Run-DivIDE.bat first.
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

for /f "delims=" %%B in ('git branch --show-current') do set "CURRENT_BRANCH=%%B"
if not "%CURRENT_BRANCH%"=="%BRANCH%" (
    echo ERROR: Current branch is "%CURRENT_BRANCH%".
    echo Switch to "%BRANCH%" before uploading the DivIDE log.
    popd
    pause
    exit /b 1
)

echo Fetching the latest remote branch state...
git fetch origin
if errorlevel 1 goto :error

for /f "tokens=1,2" %%A in ('git rev-list --left-right --count HEAD...origin/%BRANCH%') do (
    set "AHEAD=%%A"
    set "BEHIND=%%B"
)
if not defined AHEAD goto :error
if not "%BEHIND%"=="0" (
    echo ERROR: Local branch is behind origin/%BRANCH% by %BEHIND% commit(s).
    echo No pull was performed. Synchronize the branch separately, then retry.
    popd
    pause
    exit /b 1
)
if not "%AHEAD%"=="0" (
    echo ERROR: Local branch is ahead of origin/%BRANCH% by %AHEAD% commit(s).
    echo Push or reconcile those commits separately, then retry.
    popd
    pause
    exit /b 1
)

echo.
echo Splitting divide_console.txt into UTF-8 text parts (700 KiB maximum)...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $src=$env:DIVIDE_LOG; $dir=$env:DIVIDE_DIR; $enc=New-Object System.Text.UTF8Encoding($false); Get-ChildItem -LiteralPath $dir -Filter 'divide_console.part*.txt' -ErrorAction SilentlyContinue | Remove-Item -Force; $part=1; $size=0; $lines=New-Object 'System.Collections.Generic.List[string]'; foreach($line in [System.IO.File]::ReadLines($src)){ $n=$enc.GetByteCount($line)+2; if($size -gt 0 -and ($size+$n) -gt (700*1024)){ $name=('divide_console.part{0:D3}.txt' -f $part); [System.IO.File]::WriteAllLines([System.IO.Path]::Combine($dir,$name),$lines,$enc); Write-Host ('Created {0}: {1:N0} bytes' -f $name,$size); $part++; $lines.Clear(); $size=0 }; $lines.Add($line); $size+=$n }; if($lines.Count -gt 0){ $name=('divide_console.part{0:D3}.txt' -f $part); [System.IO.File]::WriteAllLines([System.IO.Path]::Combine($dir,$name),$lines,$enc); Write-Host ('Created {0}: {1:N0} bytes' -f $name,$size) }; if($part -eq 1 -and $lines.Count -eq 0){ throw 'The log is empty.' }"
if errorlevel 1 goto :error

echo.
echo Staging only the DivIDE log and its parts...
git add -A -- "divide_console.txt" "divide_console.part*.txt"
if errorlevel 1 goto :error

git diff --cached --quiet -- "divide_console.txt" "divide_console.part*.txt"
if not errorlevel 1 (
    echo.
    echo No changes in the DivIDE log or its parts. Nothing to commit.
    popd
    pause
    exit /b 0
)

echo.
set /p "MESSAGE=Commit message [Update DivIDE console log]: "
if not defined MESSAGE set "MESSAGE=Update DivIDE console log"

git commit -m "%MESSAGE%" -- "divide_console.txt" "divide_console.part*.txt"
if errorlevel 1 goto :error

echo.
echo Pushing DivIDE log and parts to origin/%BRANCH%...
git push origin "HEAD:%BRANCH%"
if errorlevel 1 goto :error

echo.
echo SUCCESS: DivIDE log and sub-1MB parts committed and pushed.
echo The assistant can read divide_console.part001.txt, part002.txt, etc.
popd
pause
exit /b 0

:error
echo.
echo ERROR: Git or log-splitting operation failed. Review the message above.
echo Only DivIDE log paths were explicitly staged and committed.
popd
pause
exit /b 1
