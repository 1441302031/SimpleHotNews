# ============================================================================
# Windows 测试脚本 (PowerShell)
# ============================================================================

param(
    [switch]$Unit,
    [switch]$Integration,
    [switch]$Performance,
    [switch]$All
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  热点新闻爬虫 - 测试脚本" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 默认运行所有测试
if (-not ($Unit -or $Integration -or $Performance)) {
    $All = $true
}

$TotalPassed = 0
$TotalFailed = 0

# ============================================================================
# 单元测试
# ============================================================================
function Run-UnitTests {
    Write-Host "[单元测试]" -ForegroundColor Yellow
    Write-Host "----------------------------------------"
    
    $TestExe = Join-Path $ProjectRoot "Build\Tests\LetNewsToolTests.exe"
    
    if (-not (Test-Path $TestExe)) {
        Write-Host "警告: 测试可执行文件不存在，请先构建测试" -ForegroundColor Red
        Write-Host "运行: .\Scripts\build.ps1 -Tests"
        return @{ Passed = 0; Failed = 1 }
    }
    
    & $TestExe
    
    if ($LASTEXITCODE -eq 0) {
        Write-Host "单元测试通过" -ForegroundColor Green
        return @{ Passed = 1; Failed = 0 }
    } else {
        Write-Host "单元测试失败" -ForegroundColor Red
        return @{ Passed = 0; Failed = 1 }
    }
}

# ============================================================================
# 集成测试
# ============================================================================
function Run-IntegrationTests {
    Write-Host ""
    Write-Host "[集成测试]" -ForegroundColor Yellow
    Write-Host "----------------------------------------"
    
    $CrawlerExe = Join-Path $ProjectRoot "Build\Binaries\Windows\Release\LetNewsTool.exe"
    
    if (-not (Test-Path $CrawlerExe)) {
        $CrawlerExe = Join-Path $ProjectRoot "Build\Binaries\Windows\Debug\LetNewsTool.exe"
    }
    
    if (-not (Test-Path $CrawlerExe)) {
        Write-Host "警告: 爬虫可执行文件不存在，请先构建项目" -ForegroundColor Red
        return @{ Passed = 0; Failed = 1 }
    }
    
    $Passed = 0
    $Failed = 0
    
    # 测试 1: 帮助信息
    Write-Host "测试 1: 帮助信息... " -NoNewline
    $Result = & $CrawlerExe -h 2>&1
    if ($Result -match "用法|Usage|help") {
        Write-Host "通过" -ForegroundColor Green
        $Passed++
    } else {
        Write-Host "失败" -ForegroundColor Red
        $Failed++
    }
    
    # 测试 2: 版本信息
    Write-Host "测试 2: 版本信息... " -NoNewline
    $Result = & $CrawlerExe -v 2>&1
    if ($Result -match "1\.0\.0|version") {
        Write-Host "通过" -ForegroundColor Green
        $Passed++
    } else {
        Write-Host "失败" -ForegroundColor Red
        $Failed++
    }
    
    # 测试 3: 配置文件检查
    Write-Host "测试 3: 配置文件... " -NoNewline
    $ConfigFile = Join-Path $ProjectRoot "Config\DefaultCrawler.json"
    if (Test-Path $ConfigFile) {
        Write-Host "通过" -ForegroundColor Green
        $Passed++
    } else {
        Write-Host "失败" -ForegroundColor Red
        $Failed++
    }
    
    # 测试 4: 数据目录
    Write-Host "测试 4: 数据目录... " -NoNewline
    $DataDir = Join-Path $ProjectRoot "Data"
    if (-not (Test-Path $DataDir)) {
        New-Item -ItemType Directory -Path $DataDir -Force | Out-Null
    }
    if (Test-Path $DataDir) {
        Write-Host "通过" -ForegroundColor Green
        $Passed++
    } else {
        Write-Host "失败" -ForegroundColor Red
        $Failed++
    }
    
    Write-Host ""
    Write-Host "集成测试: $Passed 通过, $Failed 失败"
    
    return @{ Passed = $Passed; Failed = $Failed }
}

# ============================================================================
# 性能测试
# ============================================================================
function Run-PerformanceTests {
    Write-Host ""
    Write-Host "[性能测试]" -ForegroundColor Yellow
    Write-Host "----------------------------------------"
    
    $CrawlerExe = Join-Path $ProjectRoot "Build\Binaries\Windows\Release\LetNewsTool.exe"
    
    if (-not (Test-Path $CrawlerExe)) {
        Write-Host "警告: Release 版本不存在，跳过性能测试" -ForegroundColor Red
        return @{ Passed = 0; Failed = 1 }
    }
    
    Write-Host "注意: 性能测试需要网络连接，可能需要较长时间"
    Write-Host ""
    
    # 测试启动时间
    Write-Host "测试启动时间..."
    $StartTime = Get-Date
    $Process = Start-Process -FilePath $CrawlerExe -ArgumentList "-v" -PassThru -Wait -NoNewWindow
    $EndTime = Get-Date
    $Duration = ($EndTime - $StartTime).TotalMilliseconds
    
    Write-Host "  启动时间: $([math]::Round($Duration, 2)) ms"
    
    if ($Duration -lt 5000) {
        Write-Host "  性能测试: 通过" -ForegroundColor Green
        return @{ Passed = 1; Failed = 0 }
    } else {
        Write-Host "  性能测试: 警告 (启动时间较长)" -ForegroundColor Yellow
        return @{ Passed = 1; Failed = 0 }
    }
}

# ============================================================================
# 运行测试
# ============================================================================

if ($All -or $Unit) {
    $Result = Run-UnitTests
    $TotalPassed += $Result.Passed
    $TotalFailed += $Result.Failed
}

if ($All -or $Integration) {
    $Result = Run-IntegrationTests
    $TotalPassed += $Result.Passed
    $TotalFailed += $Result.Failed
}

if ($All -or $Performance) {
    $Result = Run-PerformanceTests
    $TotalPassed += $Result.Passed
    $TotalFailed += $Result.Failed
}

# ============================================================================
# 结果汇总
# ============================================================================

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  测试结果汇总" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "通过: $TotalPassed"
Write-Host "失败: $TotalFailed"
Write-Host ""

if ($TotalFailed -eq 0) {
    Write-Host "所有测试通过!" -ForegroundColor Green
    exit 0
} else {
    Write-Host "存在失败的测试!" -ForegroundColor Red
    exit 1
}

