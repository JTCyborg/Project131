@echo off
setlocal
set "ROOT=%~dp0..\.."
set "NASM="
where nasm >nul 2>nul
if not errorlevel 1 set "NASM=nasm"
if not defined NASM if exist "C:\msys64\usr\bin\nasm.exe" set "NASM=C:\msys64\usr\bin\nasm.exe"
if not defined NASM if exist "C:\msys64\ucrt64\bin\nasm.exe" set "NASM=C:\msys64\ucrt64\bin\nasm.exe"
if not defined NASM (
    echo [ERROR] NASM was not found. Install NASM with MSYS2: pacman -S nasm
    exit /b 1
)
if not exist "%ROOT%\build" mkdir "%ROOT%\build"
echo [ZXBLINK] Building PCem DOS guest link test...
"%NASM%" -f bin "%ROOT%\tools\dos\zxbus_linktest.asm" -o "%ROOT%\build\ZXBLINK.COM"
if errorlevel 1 exit /b 1
echo [OK] Created "%ROOT%\build\ZXBLINK.COM"
exit /b 0
