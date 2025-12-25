@echo off
chcp 65001 >nul
REM ============================================================================
REM Windows One-Click Dependency Installation Script
REM Double-click to run or execute in command prompt
REM ============================================================================

echo.
echo ========================================
echo   HotNews Crawler - Install Dependencies
echo ========================================
echo.

set VCPKG_ROOT=C:\vcpkg
set SCRIPT_DIR=%~dp0
set PROJECT_ROOT=%SCRIPT_DIR%..

echo Project Dir: %PROJECT_ROOT%
echo vcpkg Dir: %VCPKG_ROOT%
echo.

REM ============================================================================
REM Step 1: Check Git
REM ============================================================================
echo [1/5] Checking Git...
where git >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo   ERROR: Git not found. Please install Git first.
    echo   Download: https://git-scm.com/download/win
    pause
    exit /b 1
)
echo   Git OK

REM ============================================================================
REM Step 2: Install vcpkg
REM ============================================================================
echo.
echo [2/5] Checking vcpkg...

if exist "%VCPKG_ROOT%\vcpkg.exe" (
    echo   vcpkg already installed
) else (
    echo   Installing vcpkg...
    
    if exist "%VCPKG_ROOT%" (
        rmdir /s /q "%VCPKG_ROOT%"
    )
    
    git clone https://github.com/Microsoft/vcpkg.git "%VCPKG_ROOT%"
    
    pushd "%VCPKG_ROOT%"
    call bootstrap-vcpkg.bat -disableMetrics
    popd
    
    echo   vcpkg installed
)

REM ============================================================================
REM Step 3: Install dependencies
REM ============================================================================
echo.
echo [3/5] Installing dependencies (this may take a few minutes)...

echo   Installing curl...
"%VCPKG_ROOT%\vcpkg.exe" install curl:x64-windows
if %ERRORLEVEL% neq 0 (
    echo   FAILED to install curl!
    pause
    exit /b 1
)
echo   curl OK

echo   Installing rapidjson...
"%VCPKG_ROOT%\vcpkg.exe" install rapidjson:x64-windows
if %ERRORLEVEL% neq 0 (
    echo   FAILED to install rapidjson!
    pause
    exit /b 1
)
echo   rapidjson OK

echo   Installing spdlog...
"%VCPKG_ROOT%\vcpkg.exe" install spdlog:x64-windows
if %ERRORLEVEL% neq 0 (
    echo   FAILED to install spdlog!
    pause
    exit /b 1
)
echo   spdlog OK

echo   All dependencies installed successfully!

REM ============================================================================
REM Step 4: Integrate with system
REM ============================================================================
echo.
echo [4/5] Integrating with system...
"%VCPKG_ROOT%\vcpkg.exe" integrate install
echo   Integration complete

REM ============================================================================
REM Step 5: Show configuration info
REM ============================================================================
echo.
echo [5/5] Configuration Info
echo.
echo ========================================
echo   Installation Complete!
echo ========================================
echo.
echo vcpkg Toolchain File:
echo   %VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
echo.
echo CLion Configuration:
echo   1. Open CLion
echo   2. File -^> Settings -^> Build -^> CMake
echo   3. Add to CMake options:
echo      -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
echo   4. Click Apply, then reload CMake project
echo.
echo Or run CMake manually:
echo   cmake -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
echo   cmake --build build
echo.

echo.
pause
