#!/bin/bash
# ============================================================================
# Linux/macOS 构建脚本
# ============================================================================

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# 默认参数
BUILD_TYPE="Release"
CLEAN=false
TESTS=false
VERBOSE=false

# 解析参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -t|--type)
            BUILD_TYPE="$2"
            shift 2
            ;;
        -c|--clean)
            CLEAN=true
            shift
            ;;
        --tests)
            TESTS=true
            shift
            ;;
        -v|--verbose)
            VERBOSE=true
            shift
            ;;
        -h|--help)
            echo "用法: $0 [选项]"
            echo ""
            echo "选项:"
            echo "  -t, --type TYPE    构建类型 (Debug/Release, 默认: Release)"
            echo "  -c, --clean        清理后构建"
            echo "  --tests            构建并运行测试"
            echo "  -v, --verbose      详细输出"
            echo "  -h, --help         显示帮助"
            exit 0
            ;;
        *)
            echo "未知参数: $1"
            exit 1
            ;;
    esac
done

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"

echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}  热点新闻爬虫 - 构建脚本${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""

echo "项目根目录: $PROJECT_ROOT"
echo "构建目录: $BUILD_DIR"
echo "构建类型: $BUILD_TYPE"
echo ""

# 清理
if [ "$CLEAN" = true ]; then
    echo -e "${YELLOW}[1/4] 清理构建目录...${NC}"
    rm -rf "$BUILD_DIR"
    echo -e "${GREEN}清理完成${NC}"
fi

# 创建构建目录
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# 配置 CMake
echo -e "${YELLOW}[2/4] 配置 CMake...${NC}"

CMAKE_ARGS="-DCMAKE_BUILD_TYPE=$BUILD_TYPE"

if [ "$TESTS" = true ]; then
    CMAKE_ARGS="$CMAKE_ARGS -DBUILD_TESTS=ON"
fi

if [ "$VERBOSE" = true ]; then
    echo "CMake 参数: $CMAKE_ARGS"
fi

cmake .. $CMAKE_ARGS

echo -e "${GREEN}CMake 配置完成${NC}"

# 构建
echo -e "${YELLOW}[3/4] 构建项目...${NC}"

# 获取 CPU 核心数
if [ "$(uname)" = "Darwin" ]; then
    NPROC=$(sysctl -n hw.ncpu)
else
    NPROC=$(nproc)
fi

if [ "$VERBOSE" = true ]; then
    cmake --build . --parallel "$NPROC" --verbose
else
    cmake --build . --parallel "$NPROC"
fi

echo -e "${GREEN}构建完成${NC}"

# 运行测试
if [ "$TESTS" = true ]; then
    echo -e "${YELLOW}[4/4] 运行测试...${NC}"
    ctest --output-on-failure
    
    if [ $? -ne 0 ]; then
        echo -e "${RED}测试失败!${NC}"
    else
        echo -e "${GREEN}测试通过${NC}"
    fi
fi

# 确定输出路径
if [ "$(uname)" = "Darwin" ]; then
    PLATFORM="Darwin"
else
    PLATFORM="Linux"
fi

OUTPUT_PATH="$PROJECT_ROOT/Build/Binaries/$PLATFORM/LetNewsTool"

echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${GREEN}  构建成功!${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""
echo "可执行文件: $OUTPUT_PATH"
echo ""

# 使用提示
echo -e "${YELLOW}使用方法:${NC}"
echo "  $OUTPUT_PATH -h     # 显示帮助"
echo "  $OUTPUT_PATH -n     # 抓取一次"
echo "  $OUTPUT_PATH        # 交互模式"
echo ""

