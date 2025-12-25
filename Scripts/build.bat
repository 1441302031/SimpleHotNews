@echo off
chcp 65001 >nul
REM ============================================================================
REM Windows One-Click Dependency Installation Script
REM Double-click to run or execute in command prompt
REM ============================================================================

echo.
echo ========================================
echo   HotNews Crawler - Build
echo ========================================
echo.

set VCPKG_ROOT=C:\vcpkg
set SCRIPT_DIR=%~dp0
set PROJECT_ROOT=%SCRIPT_DIR%..

REM ============================================================================
REM Step 1: Build Project
REM ============================================================================
echo [1/1] Building project...
echo.

REM Change to project root directory
pushd "%PROJECT_ROOT%"
echo Current directory: %CD%
echo.

REM Configure CMake
echo Configuring CMake...
cmake -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    popd
    pause
    exit /b 1
)

REM Build project
echo.
echo Building project...
cmake --build build --config Release
if %ERRORLEVEL% neq 0 (
    echo Build failed!
    popd
    pause
    exit /b 1
)

popd

echo.
echo ========================================
echo   Build Complete!
echo ========================================
echo.
echo Executable: %PROJECT_ROOT%\build\Release\LetNewsTool.exe

echo.
pause