# ============================================================================
# Windows 构建脚本 (PowerShell)
# ============================================================================

param(
    [string]$BuildType = "Release",
    [switch]$Clean,
    [switch]$Tests,
    [switch]$Verbose
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$BuildDir = Join-Path $ProjectRoot "build"

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  热点新闻爬虫 - 构建脚本" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 显示配置
Write-Host "项目根目录: $ProjectRoot"
Write-Host "构建目录: $BuildDir"
Write-Host "构建类型: $BuildType"
Write-Host ""

# 清理
if ($Clean) {
    Write-Host "[1/4] 清理构建目录..." -ForegroundColor Yellow
    if (Test-Path $BuildDir) {
        Remove-Item -Recurse -Force $BuildDir
    }
    Write-Host "清理完成" -ForegroundColor Green
}

# 创建构建目录
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

# 配置 CMake
Write-Host "[2/4] 配置 CMake..." -ForegroundColor Yellow
Push-Location $BuildDir

$CMakeArgs = @(
    "..",
    "-G", "Visual Studio 17 2022",
    "-A", "x64"
)

if ($Tests) {
    $CMakeArgs += "-DBUILD_TESTS=ON"
}

if ($Verbose) {
    Write-Host "CMake 参数: $CMakeArgs"
}

& cmake $CMakeArgs

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake 配置失败!" -ForegroundColor Red
    Pop-Location
    exit 1
}

Write-Host "CMake 配置完成" -ForegroundColor Green

# 构建
Write-Host "[3/4] 构建项目..." -ForegroundColor Yellow

$BuildArgs = @(
    "--build", ".",
    "--config", $BuildType,
    "--parallel"
)

if ($Verbose) {
    $BuildArgs += "--verbose"
}

& cmake $BuildArgs

if ($LASTEXITCODE -ne 0) {
    Write-Host "构建失败!" -ForegroundColor Red
    Pop-Location
    exit 1
}

Write-Host "构建完成" -ForegroundColor Green

# 运行测试
if ($Tests) {
    Write-Host "[4/4] 运行测试..." -ForegroundColor Yellow
    & ctest --output-on-failure -C $BuildType
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "测试失败!" -ForegroundColor Red
    } else {
        Write-Host "测试通过" -ForegroundColor Green
    }
}

Pop-Location

# 输出结果
$OutputPath = Join-Path $ProjectRoot "Build\Binaries\Windows\$BuildType\LetNewsTool.exe"
Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  构建成功!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "可执行文件: $OutputPath"
Write-Host ""

# 使用提示
Write-Host "使用方法:" -ForegroundColor Yellow
Write-Host "  .\Build\Binaries\Windows\$BuildType\LetNewsTool.exe -h     # 显示帮助"
Write-Host "  .\Build\Binaries\Windows\$BuildType\LetNewsTool.exe -n     # 抓取一次"
Write-Host "  .\Build\Binaries\Windows\$BuildType\LetNewsTool.exe        # 交互模式"
Write-Host ""

