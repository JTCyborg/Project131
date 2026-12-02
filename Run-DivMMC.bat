@echo off
setlocal EnableExtensions

rem Project131 DivMMC diagnostic launcher.
set "ROOT=%~dp0"
set "EMU_DIR=%ROOT%x32"
set "EMU=%EMU_DIR%\emul.exe"
set "BUILD_INFO=%EMU_DIR%\build-info.txt"
set "LOG=%ROOT%divmmc_console.txt"
set "P131_ROOT=%ROOT%"
set "P131_EMU=%EMU%"
set "P131_BUILD_INFO=%BUILD_INFO%"
set "P131_MAKEFILE=%ROOT%Makefile"
set "P131_DIVMMC_SOURCE=%ROOT%divmmc_rewrite.cpp"

if not exist "%EMU%" (
    echo [ERROR] Emulator not found: "%EMU%"
    echo Run Build-Project131-Debug.bat first.
    pause
    exit /b 1
)
if not exist "%BUILD_INFO%" (
    echo [ERROR] Build manifest not found: "%BUILD_INFO%"
    echo Run Build-Project131-Debug.bat first.
    pause
    exit /b 1
)
if not exist "%P131_MAKEFILE%" (
    echo [ERROR] Root Makefile not found.
    pause
    exit /b 1
)
if not exist "%P131_DIVMMC_SOURCE%" (
    echo [ERROR] Active DivMMC source divmmc_rewrite.cpp not found.
    pause
    exit /b 1
)

echo Verifying emulator and active build inputs against the manifest...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command ^
 "$ErrorActionPreference='Stop'; $d=@{}; foreach($line in Get-Content -LiteralPath $env:P131_BUILD_INFO){if($line -match '^([^=]+)=(.*)
if errorlevel 1 (
    echo [ERROR] Build verification failed.
    echo Rebuild before running. The emulator will not be started.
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
echo Emulator closed with exit code %RUN_RC%.
echo Log saved to: "%LOG%"
pause
exit /b %RUN_RC%
){$d[$matches[1]]=$matches[2]}}; foreach($k in @('EXE_SHA256','MAKEFILE_SHA256','DIVMMC_SOURCE_SHA256')){if(-not $d.ContainsKey($k)){throw ('Manifest field missing: '+$k)}}; $actual=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:P131_EMU).Hash; if($actual -ne $d['EXE_SHA256']){throw 'emul.exe does not match the successful build manifest'}; $actual=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:P131_MAKEFILE).Hash; if($actual -ne $d['MAKEFILE_SHA256']){throw 'Makefile does not match the successful build manifest'}; $actual=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:P131_DIVMMC_SOURCE).Hash; if($actual -ne $d['DIVMMC_SOURCE_SHA256']){throw 'divmmc_rewrite.cpp does not match the successful build manifest'}; Write-Host '[OK] EXE, Makefile and divmmc_rewrite.cpp match the last successful build.'"
if errorlevel 1 (
    echo [ERROR] Build verification failed.
    echo Rebuild before running. The emulator will not be started.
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
echo Emulator closed with exit code %RUN_RC%.
echo Log saved to: "%LOG%"
pause
exit /b %RUN_RC%
