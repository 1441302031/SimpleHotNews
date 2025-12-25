@echo off
chcp 65001 >nul

echo.
echo ========================================
echo   HotNews Crawler - Start
echo ========================================
echo.

set SCRIPT_DIR=%~dp0
set PROJECT_ROOT=%SCRIPT_DIR%..
set EXE_DIR=%PROJECT_ROOT%\Build\Binaries\Windows\Release\LetNewsTool.exe

echo project path: %EXE_DIR%
call %EXE_DIR%

echo.
pause