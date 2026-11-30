@echo off
setlocal

rem Project131 DivMMC diagnostic launcher.
rem Run the emulator from x32 and capture its console output in the repo root.

set "ROOT=%~dp0"
set "EMU_DIR=%ROOT%x32"
set "EMU=%EMU_DIR%\emul.exe"
set "LOG=%ROOT%divmmc_console.txt"

if not exist "%EMU%" (
    echo ERROR: Emulator not found:
    echo "%EMU%"
    pause
    exit /b 1
)

echo Starting UnrealSpeccy...
echo Console output: "%LOG%"
echo.

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -Command ^
  "& { Set-Location -LiteralPath '%EMU_DIR%'; & '.\emul.exe' 2^>^&1 | Tee-Object -FilePath '%LOG%' }"

echo.
echo Emulator closed. Log saved to:
echo "%LOG%"
pause
endlocal
