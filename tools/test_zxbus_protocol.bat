@echo off
setlocal
set "ROOT=%~dp0.."
set "CXX=%CXX%"

if not defined CXX (
    where g++ >nul 2>nul
    if not errorlevel 1 set "CXX=g++"
)
if not defined CXX if exist "C:\msys64\ucrt64\bin\g++.exe" set "CXX=C:\msys64\ucrt64\bin\g++.exe"

if not defined CXX (
    echo [ERROR] g++ was not found. Install MinGW-w64 or set CXX to g++.exe.
    exit /b 1
)

if not exist "%ROOT%\build" mkdir "%ROOT%\build"

echo [ZXBus] Building mailbox protocol tests...
"%CXX%" -std=c++11 -Wall -Wextra -Werror ^
    -I"%ROOT%\i486" ^
    "%ROOT%\tools\test_zxbus_protocol.cpp" ^
    "%ROOT%\i486\zxbus.cpp" ^
    "%ROOT%\i486\zxbus_commands.cpp" ^
    -o "%ROOT%\build\zxbus_protocol_test.exe"
if errorlevel 1 exit /b 1

echo [ZXBus] Running mailbox protocol tests...
"%ROOT%\build\zxbus_protocol_test.exe"
if errorlevel 1 exit /b 1

echo [Bridge] Building dual-window memory tests...
"%CXX%" -std=c++11 -Wall -Wextra -Werror ^
    -I"%ROOT%\i486" ^
    "%ROOT%\tools\test_bridge_memory.cpp" ^
    "%ROOT%\i486\bridge_memory.cpp" ^
    -o "%ROOT%\build\bridge_memory_test.exe"
if errorlevel 1 exit /b 1

echo [Bridge] Running dual-window memory tests...
"%ROOT%\build\bridge_memory_test.exe"
if errorlevel 1 exit /b 1

echo [Bridge] Building symmetric session tests...
"%CXX%" -std=c++11 -Wall -Wextra -Werror ^
    -I"%ROOT%\i486" ^
    "%ROOT%\tools\test_bridge_session.cpp" ^
    "%ROOT%\i486\bridge_session.cpp" ^
    -o "%ROOT%\build\bridge_session_test.exe"
if errorlevel 1 exit /b 1

echo [Bridge] Running symmetric session tests...
"%ROOT%\build\bridge_session_test.exe"
if errorlevel 1 exit /b 1

echo [ISA] Building PC ISA bridge device model tests...
"%CXX%" -std=c++11 -Wall -Wextra -Werror ^
    -I"%ROOT%\i486" ^
    "%ROOT%\tools\test_isa_bridge_device.cpp" ^
    "%ROOT%\i486\isa_bridge_device.cpp" ^
    "%ROOT%\i486\bridge_memory.cpp" ^
    "%ROOT%\i486\zxbus.cpp" ^
    -o "%ROOT%\build\isa_bridge_device_test.exe"
if errorlevel 1 exit /b 1

echo [ISA] Running PC ISA bridge device model tests...
"%ROOT%\build\isa_bridge_device_test.exe"
if errorlevel 1 exit /b 1


echo [PCem] Building C ABI bridge runtime tests...
"%CXX%" -std=c++11 -Wall -Wextra -Werror ^
    -I"%ROOT%\i486" ^
    -I"%ROOT%\tools\pcem-patches" ^
    "%ROOT%\tools\test_pcem_bridge_runtime.cpp" ^
    "%ROOT%\tools\pcem-patches\project131_bridge_runtime.cpp" ^
    "%ROOT%\i486\bridge_session.cpp" ^
    "%ROOT%\i486\isa_bridge_device.cpp" ^
    "%ROOT%\i486\bridge_memory.cpp" ^
    "%ROOT%\i486\zxbus.cpp" ^
    -o "%ROOT%\build\pcem_bridge_runtime_test.exe"
if errorlevel 1 exit /b 1

echo [PCem] Running C ABI bridge runtime tests...
"%ROOT%\build\pcem_bridge_runtime_test.exe"
if errorlevel 1 exit /b 1

echo [OK] ZXBus mailbox, bridge memory, session, ISA device and PCem runtime tests passed.
exit /b 0
