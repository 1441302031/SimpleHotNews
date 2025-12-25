<# 
.SYNOPSIS
    Windows dependency installation script for HotNews Crawler
.DESCRIPTION
    Installs vcpkg and required dependencies (curl, rapidjson, spdlog)
.NOTES
    Run with: powershell -ExecutionPolicy Bypass -File install_deps.ps1
#>

$ErrorActionPreference = "Stop"

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  HotNews Crawler - Install Dependencies" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Get project root
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir
$VcpkgRoot = "C:\vcpkg"

Write-Host "Project Dir: $ProjectRoot"
Write-Host "vcpkg Dir: $VcpkgRoot"
Write-Host ""

# Step 1: Check Git
Write-Host "[1/5] Checking Git..." -ForegroundColor Yellow
$git = Get-Command git -ErrorAction SilentlyContinue
if (-not $git) {
    Write-Host "  ERROR: Git not found. Please install Git first." -ForegroundColor Red
    Write-Host "  Download: https://git-scm.com/download/win"
    exit 1
}
Write-Host "  Git OK" -ForegroundColor Green

# Step 2: Install vcpkg
Write-Host ""
Write-Host "[2/5] Checking vcpkg..." -ForegroundColor Yellow

if (Test-Path "$VcpkgRoot\vcpkg.exe") {
    Write-Host "  vcpkg already installed" -ForegroundColor Green
} else {
    Write-Host "  Installing vcpkg..." -ForegroundColor Cyan
    
    if (Test-Path $VcpkgRoot) {
        Remove-Item -Recurse -Force $VcpkgRoot
    }
    
    & git clone https://github.com/Microsoft/vcpkg.git $VcpkgRoot
    
    Push-Location $VcpkgRoot
    & .\bootstrap-vcpkg.bat -disableMetrics
    Pop-Location
    
    Write-Host "  vcpkg installed" -ForegroundColor Green
}

# Step 3: Install dependencies
Write-Host ""
Write-Host "[3/5] Installing dependencies (this may take a few minutes)..." -ForegroundColor Yellow

$deps = @("curl:x64-windows", "rapidjson:x64-windows", "spdlog:x64-windows")

foreach ($dep in $deps) {
    Write-Host "  Installing $dep..." -ForegroundColor Cyan
    & "$VcpkgRoot\vcpkg.exe" install $dep
    if ($LASTEXITCODE -ne 0) {
        Write-Host "  FAILED to install $dep" -ForegroundColor Red
        exit 1
    }
    Write-Host "  $dep OK" -ForegroundColor Green
}

# Step 4: Integrate
Write-Host ""
Write-Host "[4/5] Integrating with system..." -ForegroundColor Yellow
& "$VcpkgRoot\vcpkg.exe" integrate install
Write-Host "  Integration complete" -ForegroundColor Green

# Step 5: Create CMakePresets.json
Write-Host ""
Write-Host "[5/5] Creating CMake configuration..." -ForegroundColor Yellow

$toolchainPath = "$VcpkgRoot/scripts/buildsystems/vcpkg.cmake" -replace '\\', '/'

$presetsContent = @"
{
    "version": 3,
    "configurePresets": [
        {
            "name": "vcpkg",
            "displayName": "vcpkg Configuration",
            "generator": "Ninja",
            "binaryDir": "`${sourceDir}/cmake-build-debug",
            "cacheVariables": {
                "CMAKE_TOOLCHAIN_FILE": "$toolchainPath",
                "CMAKE_BUILD_TYPE": "Debug"
            }
        },
        {
            "name": "vcpkg-release",
            "displayName": "vcpkg Release",
            "generator": "Ninja",
            "binaryDir": "`${sourceDir}/cmake-build-release",
            "cacheVariables": {
                "CMAKE_TOOLCHAIN_FILE": "$toolchainPath",
                "CMAKE_BUILD_TYPE": "Release"
            }
        }
    ]
}
"@

$presetsContent | Out-File -FilePath "$ProjectRoot\CMakePresets.json" -Encoding ASCII
Write-Host "  CMakePresets.json created" -ForegroundColor Green

# Done
Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  Installation Complete!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Toolchain file:" -ForegroundColor Yellow
Write-Host "  $VcpkgRoot\scripts\buildsystems\vcpkg.cmake"
Write-Host ""
Write-Host "CLion Setup:" -ForegroundColor Yellow
Write-Host "  1. File -> Settings -> Build -> CMake"
Write-Host "  2. Add to CMake options:"
Write-Host "     -DCMAKE_TOOLCHAIN_FILE=$VcpkgRoot\scripts\buildsystems\vcpkg.cmake" -ForegroundColor White
Write-Host "  3. Click Apply and reload CMake project"
Write-Host ""
Write-Host "Or use CMakePresets.json (CLion 2021.2+):" -ForegroundColor Yellow
Write-Host "  1. File -> Reload CMake Project"
Write-Host "  2. Select 'vcpkg' preset"
Write-Host ""
