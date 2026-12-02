@echo off
setlocal EnableExtensions
title Project131 - x86 Debug Build

cd /d "%~dp0"
if errorlevel 1 goto :error

set "P131_ROOT=%CD%"
set "EMU=%P131_ROOT%\x32\emul.exe"
set "BUILD_INFO=%P131_ROOT%\x32\build-info.txt"
set "BACKUP_TAG=%RANDOM%_%RANDOM%"
set "EMU_BACKUP=%TEMP%\Project131-emul-%BACKUP_TAG%.exe"
set "INFO_BACKUP=%TEMP%\Project131-build-info-%BACKUP_TAG%.txt"
set "HAD_OLD_EMU="
set "HAD_OLD_INFO="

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

echo [1/4] Preserving the previous executable and manifest...
if exist "%EMU%" (
    copy /y "%EMU%" "%EMU_BACKUP%" >nul
    if errorlevel 1 (
        echo [ERROR] Could not back up the previous emulator.
        goto :error
    )
    set "HAD_OLD_EMU=1"
)
if exist "%BUILD_INFO%" (
    copy /y "%BUILD_INFO%" "%INFO_BACKUP%" >nul
    if errorlevel 1 (
        echo [ERROR] Could not back up the previous build manifest.
        goto :error
    )
    set "HAD_OLD_INFO=1"
)

if exist "%EMU%" del /f /q "%EMU%"
if exist "%EMU%" (
    echo [ERROR] Cannot move the previous emulator out of the build path.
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
set "P131_ROOT=%P131_ROOT%"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command ^
 "$ErrorActionPreference='Stop'; $r=$env:P131_ROOT; $e=Join-Path $r 'x32\emul.exe'; $m=Join-Path $r 'x32\build-info.txt'; $git='UNKNOWN'; $dirty='UNKNOWN'; try { $git=(& git -C $r rev-parse HEAD 2>$null); if($LASTEXITCODE -ne 0){$git='UNKNOWN'}; $s=(& git -C $r status --porcelain 2>$null); if($LASTEXITCODE -eq 0){$dirty=if($s){'YES'}else{'NO'}} } catch {}; $size=(Get-Item -LiteralPath $e).Length; $exeHash=(Get-FileHash -Algorithm SHA256 -LiteralPath $e).Hash; $makeHash=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $r 'Makefile')).Hash; $srcHash=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $r 'divmmc_rewrite.cpp')).Hash; $built=[DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ'); $content=('COMMIT={0}'+'\r\nWORKTREE_DIRTY={1}'+'\r\nEXE=x32/emul.exe'+'\r\nEXE_SIZE={2}'+'\r\nEXE_SHA256={3}'+'\r\nMAKEFILE_SHA256={4}'+'\r\nDIVMMC_SOURCE_SHA256={5}'+'\r\nBUILT_UTC={6}'+'\r\n' -f $git,$dirty,$size,$exeHash,$makeHash,$srcHash,$built); [System.IO.File]::WriteAllText($m,$content,[System.Text.Encoding]::ASCII)"
if errorlevel 1 (
    echo [ERROR] Could not write the build manifest.
    goto :error
)
if not exist "%BUILD_INFO%" (
    echo [ERROR] Build manifest was not created.
    goto :error
)

del /q "%EMU_BACKUP%" "%INFO_BACKUP%" 2>nul
echo.
type "%BUILD_INFO%"
echo.
echo [OK] New emulator built. Previous executable was retained until this build passed.
echo Run-DivMMC.bat will verify the EXE and active source fingerprints.
echo.
pause
exit /b 0

:error
echo.
echo [ERROR] Project131 build pipeline failed.
if defined HAD_OLD_EMU (
    if exist "%EMU%" del /f /q "%EMU%"
    if exist "%EMU_BACKUP%" copy /y "%EMU_BACKUP%" "%EMU%" >nul
    if exist "%EMU%" echo [RECOVERY] Previous emulator restored.
) else (
    if exist "%EMU%" del /f /q "%EMU%"
)
if defined HAD_OLD_INFO (
    if exist "%BUILD_INFO%" del /f /q "%BUILD_INFO%"
    if exist "%INFO_BACKUP%" copy /y "%INFO_BACKUP%" "%BUILD_INFO%" >nul
)
echo Do not run a partially built executable.
echo.
pause
exit /b 1
