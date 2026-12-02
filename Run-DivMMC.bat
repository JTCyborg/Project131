@echo off
setlocal EnableExtensions

rem Project131 DivMMC diagnostic launcher.
set "ROOT=%~dp0"
set "EMU_DIR=%ROOT%x32"
set "EMU=%EMU_DIR%\emul.exe"
set "BUILD_INFO=%EMU_DIR%\build-info.txt"
set "LOG=%ROOT%divmmc_console.txt"
set "P131_EMU=%EMU%"
set "P131_BUILD_INFO=%BUILD_INFO%"

if not exist "%EMU%" (
    echo [ERROR] Emulator not found:
    echo         "%EMU%"
    echo Run Build-Project131-Debug.bat first.
    pause
    exit /b 1
)
if not exist "%BUILD_INFO%" (
    echo [ERROR] Build manifest not found:
    echo         "%BUILD_INFO%"
    echo Run Build-Project131-Debug.bat first.
    pause
    exit /b 1
)

echo Verifying emulator against build manifest...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command ^
 "$ErrorActionPreference='Stop'; $m=Get-Content -LiteralPath $env:P131_BUILD_INFO; $line=$m | Where-Object { $_ -match '^EXE_SHA256=' } | Select-Object -First 1; if(-not $line){throw 'EXE_SHA256 is missing from build manifest'}; $expected=$line.Substring('EXE_SHA256='.Length); $actual=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:P131_EMU).Hash; if($actual -ne $expected){throw 'emul.exe SHA-256 does not match the last successful build manifest'}; Write-Host ('[OK] EXE SHA-256: '+$actual)"
if errorlevel 1 (
    echo [ERROR] Emulator verification failed. Rebuild before running.
    pause
    exit /b 1
)

echo.
echo Starting UnrealSpeccy...
echo Console output: "%LOG%"
echo.

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -Command ^
  "& { Set-Location -LiteralPath '%EMU_DIR%'; & '.\emul.exe' 2>&1 | Tee-Object -FilePath '%LOG%' }"

set "RUN_RC=%ERRORLEVEL%"
echo.
echo Emulator closed. Log saved to:
echo "%LOG%"
pause
exit /b %RUN_RC%
