@echo off
setlocal

rem Project131 DivIDE diagnostic launcher.
rem Run the emulator from x32 and capture its console output in the repo root.

set "ROOT=%~dp0"
set "EMU_DIR=%ROOT%x32"
set "EMU=%EMU_DIR%\emul.exe"
set "LOG=%ROOT%divide_console.txt"

if not exist "%EMU%" (
    echo ERROR: Emulator not found:
    echo "%EMU%"
    pause
    exit /b 1
)

echo Starting UnrealSpeccy with DivIDE configuration...
echo Console output: "%LOG%"
echo.

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -Command ^
  "& { Set-Location -LiteralPath '%EMU_DIR%'; & '.\emul.exe' 2>&1 | Tee-Object -FilePath '%LOG%' }"

echo.
echo Emulator closed. Log saved to:
echo "%LOG%"
pause
endlocal
