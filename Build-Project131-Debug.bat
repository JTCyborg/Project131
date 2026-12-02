@echo off
setlocal EnableExtensions
title Project131 - x86 Debug Build

cd /d "%~dp0"
if errorlevel 1 goto :error

set "P131_ROOT=%CD%"
set "EMU=%P131_ROOT%\x32\emul.exe"
set "BUILD_INFO=%P131_ROOT%\x32\build-info.txt"

echo ========================================
echo   Project131 - x86 Debug Build
echo ========================================
echo.

if not exist "%P131_ROOT%\c32-rebuild-debug.cmd" (
    echo [ERROR] c32-rebuild-debug.cmd not found.
    goto :error
)
if not exist "%P131_ROOT%\Makefile" (
    echo [ERROR] Root Makefile not found.
    goto :error
)
if not exist "%P131_ROOT%\divmmc_rewrite.cpp" (
    echo [ERROR] Active DivMMC source divmmc_rewrite.cpp not found.
    goto :error
)

echo [1/4] Removing any previous executable and build manifest...
if exist "%EMU%" del /f /q "%EMU%"
if exist "%EMU%" (
    echo [ERROR] Cannot remove previous emulator executable.
    goto :error
)
if exist "%BUILD_INFO%" del /f /q "%BUILD_INFO%"

echo.
echo [2/4] Building the x86 emulator...
call "%P131_ROOT%\c32-rebuild-debug.cmd"
set "BUILD_RC=%ERRORLEVEL%"
if not "%BUILD_RC%"=="0" (
    echo [ERROR] Build failed with exit code %BUILD_RC%.
    goto :error
)

echo.
echo [3/4] Verifying the newly produced executable...
if not exist "%EMU%" (
    echo [ERROR] Build returned success but x32\emul.exe is missing.
    goto :error
)
for %%F in ("%EMU%") do set "EMU_SIZE=%%~zF"
if "%EMU_SIZE%"=="0" (
    echo [ERROR] x32\emul.exe is empty.
    goto :error
)

echo.
echo [4/4] Recording build and source fingerprints...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command ^
 "$ErrorActionPreference='Stop'; $r=$env:P131_ROOT; $e=Join-Path $r 'x32\emul.exe'; $m=Join-Path $r 'x32\build-info.txt'; $git='UNKNOWN'; $dirty='UNKNOWN'; try { $git=(& git -C $r rev-parse HEAD 2>$null); if($LASTEXITCODE -ne 0){$git='UNKNOWN'}; $s=(& git -C $r status --porcelain 2>$null); if($LASTEXITCODE -eq 0){$dirty=if($s){'YES'}else{'NO'}} } catch {}; $lines=@('COMMIT='+$git,'WORKTREE_DIRTY='+$dirty,'EXE=x32/emul.exe','EXE_SIZE='+ (Get-Item -LiteralPath $e).Length,'EXE_SHA256='+ (Get-FileHash -Algorithm SHA256 -LiteralPath $e).Hash,'MAKEFILE_SHA256='+ (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $r 'Makefile')).Hash,'DIVMMC_SOURCE_SHA256='+ (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $r 'divmmc_rewrite.cpp')).Hash,'BUILT_UTC='+[DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ')); Set-Content -LiteralPath $m -Value $lines -Encoding ASCII"
if errorlevel 1 (
    echo [ERROR] Could not write the build manifest.
    goto :error
)
if not exist "%BUILD_INFO%" (
    echo [ERROR] Build manifest was not created.
    goto :error
)

echo.
type "%BUILD_INFO%"
echo.
echo [OK] New emulator built. Run-DivMMC.bat will verify its SHA-256 before launch.
echo.
pause
exit /b 0

:error
echo.
echo [ERROR] Project131 build pipeline failed.
echo Do not run the emulator or upload a diagnostic log.
echo.
pause
exit /b 1
