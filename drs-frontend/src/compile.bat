@echo off
chcp 65001 >nul 2>&1
REM ==============================================================
REM  DRS Frontend - Compile and Launch GUI (Windows)
REM ==============================================================
echo.
echo  ================================================
echo    DRS Manager GUI - Compile and Launch
echo  ================================================
echo.

REM Check if javac is available
where javac >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo  [ERROR] Java compiler javac not found!
    echo  Please install JDK 11 or later
    echo  Download: https://adoptium.net/
    echo.
    pause
    exit /b 1
)
echo  [OK] Java compiler found

REM Check if java is available
where java >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo  [ERROR] Java Runtime java not found!
    pause
    exit /b 1
)
echo  [OK] Java runtime found
echo.

REM Navigate to src directory
cd /d "%~dp0"

echo  Compiling Java sources...
echo.
javac -encoding UTF-8 *.java

if %ERRORLEVEL% neq 0 goto COMPILE_FAIL

echo.
echo  ================================================
echo           Compilation SUCCESS
echo  ================================================
echo.
echo  Starting DRS Manager GUI...
echo  Make sure the backend server is running!
echo.
java DRSManagerGUI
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
