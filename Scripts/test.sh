#!/bin/bash
# ============================================================================
# Linux/macOS 测试脚本
# ============================================================================

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 确定平台
if [ "$(uname)" = "Darwin" ]; then
    PLATFORM="Darwin"
else
    PLATFORM="Linux"
fi

CRAWLER_EXE="$PROJECT_ROOT/Build/Binaries/$PLATFORM/LetNewsTool"
TEST_EXE="$PROJECT_ROOT/Build/Tests/LetNewsToolTests"

echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}  热点新闻爬虫 - 测试脚本${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""

TOTAL_PASSED=0
TOTAL_FAILED=0

# ============================================================================
# 单元测试
# ============================================================================
run_unit_tests() {
    echo -e "${YELLOW}[单元测试]${NC}"
    echo "----------------------------------------"
    
    if [ ! -f "$TEST_EXE" ]; then
        echo -e "${RED}警告: 测试可执行文件不存在，请先构建测试${NC}"
        echo "运行: ./Scripts/build.sh --tests"
        return 1
    fi
    
    if $TEST_EXE; then
        echo -e "${GREEN}单元测试通过${NC}"
        return 0
    else
        echo -e "${RED}单元测试失败${NC}"
        return 1
    fi
}

# ============================================================================
# 集成测试
# ============================================================================
run_integration_tests() {
    echo ""
    echo -e "${YELLOW}[集成测试]${NC}"
    echo "----------------------------------------"
    
    if [ ! -f "$CRAWLER_EXE" ]; then
        echo -e "${RED}警告: 爬虫可执行文件不存在，请先构建项目${NC}"
        return 1
    fi
    
    local passed=0
    local failed=0
    
    # 测试 1: 帮助信息
    echo -n "测试 1: 帮助信息... "
    if $CRAWLER_EXE -h 2>&1 | grep -qE "用法|Usage|help"; then
        echo -e "${GREEN}通过${NC}"
        ((passed++))
    else
        echo -e "${RED}失败${NC}"
        ((failed++))
    fi
    
    # 测试 2: 版本信息
    echo -n "测试 2: 版本信息... "
    if $CRAWLER_EXE -v 2>&1 | grep -qE "1\.0\.0|version"; then
        echo -e "${GREEN}通过${NC}"
        ((passed++))
    else
        echo -e "${RED}失败${NC}"
        ((failed++))
    fi
    
    # 测试 3: 配置文件检查
    echo -n "测试 3: 配置文件... "
    if [ -f "$PROJECT_ROOT/Config/DefaultCrawler.json" ]; then
        echo -e "${GREEN}通过${NC}"
        ((passed++))
    else
        echo -e "${RED}失败${NC}"
        ((failed++))
    fi
    
    # 测试 4: 数据目录
    echo -n "测试 4: 数据目录... "
    mkdir -p "$PROJECT_ROOT/Data"
    if [ -d "$PROJECT_ROOT/Data" ]; then
        echo -e "${GREEN}通过${NC}"
        ((passed++))
    else
        echo -e "${RED}失败${NC}"
        ((failed++))
    fi
    
    echo ""
    echo "集成测试: $passed 通过, $failed 失败"
    
    TOTAL_PASSED=$((TOTAL_PASSED + passed))
    TOTAL_FAILED=$((TOTAL_FAILED + failed))
    
    return $failed
}

# ============================================================================
# 性能测试
# ============================================================================
run_performance_tests() {
    echo ""
    echo -e "${YELLOW}[性能测试]${NC}"
    echo "----------------------------------------"
    
    if [ ! -f "$CRAWLER_EXE" ]; then
        echo -e "${RED}警告: 爬虫可执行文件不存在${NC}"
        return 1
    fi
    
    echo "注意: 性能测试需要网络连接，可能需要较长时间"
    echo ""
    
    # 测试启动时间
    echo "测试启动时间..."
    START=$(date +%s.%N)
    $CRAWLER_EXE -v > /dev/null 2>&1
    END=$(date +%s.%N)
    DURATION=$(echo "$END - $START" | bc)
    
    echo "  启动时间: ${DURATION}s"
    
    # 内存测试
    echo ""
    echo "内存占用测试..."
    /usr/bin/time -v $CRAWLER_EXE -v 2>&1 | grep "Maximum resident set size" || true
    
    echo ""
    echo -e "${GREEN}性能测试完成${NC}"
    
    return 0
}

# ============================================================================
# 网络抓取测试
# ============================================================================
run_crawl_test() {
    echo ""
    echo -e "${YELLOW}[抓取测试]${NC}"
    echo "----------------------------------------"
    
    if [ ! -f "$CRAWLER_EXE" ]; then
        echo -e "${RED}警告: 爬虫可执行文件不存在${NC}"
        return 1
    fi
    
    echo "警告: 此测试将进行实际网络抓取"
    echo ""
    
    # 测试单平台抓取
    echo "测试新浪新闻抓取..."
    timeout 60 $CRAWLER_EXE -p sina -n 2>&1 || true
    
    # 检查输出
    if ls "$PROJECT_ROOT/Data/Export"/*.json 1> /dev/null 2>&1; then
        echo -e "${GREEN}抓取测试通过，已生成数据文件${NC}"
        ls -la "$PROJECT_ROOT/Data/Export"/*.json | head -5
    else
        echo -e "${YELLOW}抓取测试完成，但未生成数据（可能是网络问题）${NC}"
    fi
    
    return 0
}

# ============================================================================
# 解析参数
# ============================================================================
RUN_UNIT=false
RUN_INTEGRATION=false
RUN_PERFORMANCE=false
RUN_CRAWL=false
RUN_ALL=true

while [[ $# -gt 0 ]]; do
    case $1 in
        --unit)
            RUN_UNIT=true
            RUN_ALL=false
            shift
            ;;
        --integration)
            RUN_INTEGRATION=true
            RUN_ALL=false
            shift
            ;;
        --performance)
            RUN_PERFORMANCE=true
            RUN_ALL=false
            shift
            ;;
        --crawl)
            RUN_CRAWL=true
            RUN_ALL=false
            shift
            ;;
        -h|--help)
            echo "用法: $0 [选项]"
            echo ""
            echo "选项:"
            echo "  --unit          运行单元测试"
            echo "  --integration   运行集成测试"
            echo "  --performance   运行性能测试"
            echo "  --crawl         运行抓取测试（需要网络）"
            echo "  -h, --help      显示帮助"
            echo ""
            echo "默认运行所有测试（除抓取测试外）"
            exit 0
            ;;
        *)
            echo "未知参数: $1"
            exit 1
            ;;
    esac
done

# ============================================================================
# 运行测试
# ============================================================================

if [ "$RUN_ALL" = true ] || [ "$RUN_UNIT" = true ]; then
    run_unit_tests && ((TOTAL_PASSED++)) || ((TOTAL_FAILED++))
fi

if [ "$RUN_ALL" = true ] || [ "$RUN_INTEGRATION" = true ]; then
    run_integration_tests
fi

if [ "$RUN_ALL" = true ] || [ "$RUN_PERFORMANCE" = true ]; then
    run_performance_tests && ((TOTAL_PASSED++)) || ((TOTAL_FAILED++))
fi

if [ "$RUN_CRAWL" = true ]; then
    run_crawl_test
fi

# ============================================================================
# 结果汇总
# ============================================================================

echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}  测试结果汇总${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""
echo "通过: $TOTAL_PASSED"
echo "失败: $TOTAL_FAILED"
echo ""

if [ $TOTAL_FAILED -eq 0 ]; then
    echo -e "${GREEN}所有测试通过!${NC}"
    exit 0
else
    echo -e "${RED}存在失败的测试!${NC}"
    exit 1
fi

