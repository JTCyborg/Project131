@echo off
setlocal
set "ROOT=%~dp0.."
set "CXX="
where g++ >nul 2>nul
if not errorlevel 1 set "CXX=g++"
if not defined CXX if exist "C:\msys64\ucrt64\bin\g++.exe" set "CXX=C:\msys64\ucrt64\bin\g++.exe"
if not defined CXX (
    echo [ERROR] MinGW-w64 g++ was not found.
    exit /b 1
)
if not exist "%ROOT%\build" mkdir "%ROOT%\build"
echo [IPC] Building PCem named-pipe test client...
"%CXX%" -std=c++11 -Wall -Wextra -Werror "%ROOT%\tools\pcem_ipc_client.cpp" -o "%ROOT%\build\PCEM_IPC_TEST.exe"
if errorlevel 1 exit /b 1
echo [OK] Created "%ROOT%\build\PCEM_IPC_TEST.exe"
exit /b 0
