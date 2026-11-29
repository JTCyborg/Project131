@echo off
setlocal
set "VSROOT=C:\Program Files\Microsoft Visual Studio\18\Community"
set "VSDEVCMD=%VSROOT%\Common7\Tools\VsDevCmd.bat"

if not exist "%VSDEVCMD%" (
    echo [ERROR] Visual Studio developer environment was not found:
    echo         "%VSDEVCMD%"
    exit /b 1
)

rem Build the 32-bit ATM emulator with the installed VS 2017-compatible toolset.
call "%VSDEVCMD%" -no_logo -arch=x86 -host_arch=x64 -vcvars_ver=14.16
if errorlevel 1 (
    echo [ERROR] Failed to initialize the MSVC 14.16 x86 environment.
    exit /b 1
)

where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] MSVC cl.exe is not available after VsDevCmd.
    exit /b 1
)
where nmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] nmake.exe is not available after VsDevCmd.
    exit /b 1
)

echo.
echo [BUILD] Compiler:
where cl
echo [BUILD] NMAKE:
where nmake
echo.

pushd "%~dp0sndrender"
if errorlevel 1 exit /b 1
nmake clean USE_CL=1
if errorlevel 1 goto build_failed
nmake all USE_CL=1 SSE2=1 DEBUG=1
if errorlevel 1 goto build_failed
popd

pushd "%~dp0z80"
if errorlevel 1 exit /b 1
nmake clean USE_CL=1
if errorlevel 1 goto build_failed
nmake all USE_CL=1 SSE2=1 DEBUG=1
if errorlevel 1 goto build_failed
popd

pushd "%~dp0"
if errorlevel 1 exit /b 1
nmake clean USE_CL=1
if errorlevel 1 goto build_failed
nmake all USE_CL=1 SSE2=1 DEBUG=1
if errorlevel 1 goto build_failed
popd

echo.
echo [OK] Project131 x86 debug build completed.
exit /b 0

:build_failed
set "BUILD_RC=%ERRORLEVEL%"
popd
echo.
echo [ERROR] Build failed with exit code %BUILD_RC%.
exit /b %BUILD_RC%
