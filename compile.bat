@echo off
chcp 65001 >nul 2>&1
REM ==============================================================
REM  DRS Web Server - Compile and Launch (Windows)
REM ==============================================================
echo.
echo  ================================================
echo    DRS Web Server - Compile and Launch
echo  ================================================
echo.

REM Check if g++ is available
where g++ >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo  [ERROR] C++ compiler g++ not found!
    echo  Please install MinGW-w64 or MSYS2
    echo  Download: https://www.msys2.org/
    echo.
    pause
    exit /b 1
)
echo  [OK] C++ compiler found
echo.

REM Navigate to build directory
cd /d "%~dp0"

REM Check include directory
if not exist "..\include" goto NO_INCLUDE
goto HAS_INCLUDE

:NO_INCLUDE
echo  [ERROR] include directory not found!
pause
exit /b 1

:HAS_INCLUDE
echo  Compiling DRS Web Server...
echo.

g++ -std=c++17 -Wall -Wextra -I"..\include" "..\src\main.cpp" -o drs_webserver.exe -lws2_32

if %ERRORLEVEL% neq 0 goto COMPILE_FAIL

echo.
echo  ================================================
echo           Compilation SUCCESS
echo  ================================================
echo.
echo  Executable: drs_webserver.exe
echo.
echo  Starting DRS Web Server...
echo.
drs_webserver.exe
goto END

:COMPILE_FAIL
echo.
echo  ================================================
echo           Compilation FAILED
echo  ================================================
echo.
pause
exit /b 1

:END
