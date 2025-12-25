#!/bin/bash
# ============================================================================
# Linux/macOS 一键安装依赖脚本
# 使用: chmod +x install_deps.sh && ./install_deps.sh
# ============================================================================

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}  热点新闻爬虫 - 依赖安装脚本${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 检测操作系统
OS="$(uname -s)"
echo "操作系统: $OS"
echo "项目目录: $PROJECT_ROOT"
echo ""

# ============================================================================
# Linux (apt)
# ============================================================================
install_linux_apt() {
    echo -e "${YELLOW}[1/3] 更新软件包列表...${NC}"
    sudo apt-get update
    
    echo ""
    echo -e "${YELLOW}[2/3] 安装编译工具...${NC}"
    sudo apt-get install -y \
        build-essential \
        cmake \
        ninja-build \
        git \
        pkg-config
    
    echo ""
    echo -e "${YELLOW}[3/3] 安装依赖库...${NC}"
    sudo apt-get install -y \
        libcurl4-openssl-dev \
        rapidjson-dev \
        libspdlog-dev
    
    echo ""
    echo -e "${GREEN}依赖安装完成!${NC}"
}

# ============================================================================
# Linux (yum/dnf)
# ============================================================================
install_linux_yum() {
    echo -e "${YELLOW}[1/3] 安装编译工具...${NC}"
    sudo yum install -y \
        gcc \
        gcc-c++ \
        cmake \
        ninja-build \
        git \
        pkgconfig
    
    echo ""
    echo -e "${YELLOW}[2/3] 安装依赖库...${NC}"
    sudo yum install -y \
        libcurl-devel \
        rapidjson-devel \
        spdlog-devel
    
    echo ""
    echo -e "${GREEN}依赖安装完成!${NC}"
}

# ============================================================================
# macOS (Homebrew)
# ============================================================================
install_macos() {
    # 检查 Homebrew
    if ! command -v brew &> /dev/null; then
        echo -e "${YELLOW}[1/4] 安装 Homebrew...${NC}"
        /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    else
        echo -e "${YELLOW}[1/4] Homebrew 已安装${NC}"
    fi
    
    echo ""
    echo -e "${YELLOW}[2/4] 更新 Homebrew...${NC}"
    brew update
    
    echo ""
    echo -e "${YELLOW}[3/4] 安装编译工具...${NC}"
    brew install cmake ninja git
    
    echo ""
    echo -e "${YELLOW}[4/4] 安装依赖库...${NC}"
    brew install curl rapidjson spdlog
    
    echo ""
    echo -e "${GREEN}依赖安装完成!${NC}"
}

# ============================================================================
# 使用 vcpkg (跨平台备选方案)
# ============================================================================
install_vcpkg() {
    VCPKG_ROOT="$HOME/vcpkg"
    
    echo -e "${YELLOW}[1/3] 安装 vcpkg...${NC}"
    
    if [ -d "$VCPKG_ROOT" ]; then
        echo "  vcpkg 已存在，更新中..."
        cd "$VCPKG_ROOT"
        git pull
    else
        git clone https://github.com/Microsoft/vcpkg.git "$VCPKG_ROOT"
        cd "$VCPKG_ROOT"
    fi
    
    ./bootstrap-vcpkg.sh -disableMetrics
    
    echo ""
    echo -e "${YELLOW}[2/3] 安装依赖库...${NC}"
    ./vcpkg install curl rapidjson spdlog
    
    echo ""
    echo -e "${YELLOW}[3/3] 创建环境变量...${NC}"
    
    # 添加到 shell 配置
    SHELL_RC="$HOME/.bashrc"
    if [ -f "$HOME/.zshrc" ]; then
        SHELL_RC="$HOME/.zshrc"
    fi
    
    if ! grep -q "VCPKG_ROOT" "$SHELL_RC"; then
        echo "" >> "$SHELL_RC"
        echo "# vcpkg" >> "$SHELL_RC"
        echo "export VCPKG_ROOT=\"$VCPKG_ROOT\"" >> "$SHELL_RC"
        echo "export CMAKE_TOOLCHAIN_FILE=\"\$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake\"" >> "$SHELL_RC"
    fi
    
    echo ""
    echo -e "${GREEN}vcpkg 安装完成!${NC}"
    echo ""
    echo "工具链文件: $VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    echo ""
    echo "构建命令:"
    echo "  cmake -B build -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    echo "  cmake --build build"
}

# ============================================================================
# 主逻辑
# ============================================================================

case "$OS" in
    Linux)
        # 检测包管理器
        if command -v apt-get &> /dev/null; then
            echo -e "${CYAN}检测到 Debian/Ubuntu 系统${NC}"
            echo ""
            install_linux_apt
        elif command -v yum &> /dev/null; then
            echo -e "${CYAN}检测到 CentOS/RHEL 系统${NC}"
            echo ""
            install_linux_yum
        elif command -v dnf &> /dev/null; then
            echo -e "${CYAN}检测到 Fedora 系统${NC}"
            echo ""
            install_linux_yum
        else
            echo -e "${YELLOW}未检测到支持的包管理器，使用 vcpkg${NC}"
            echo ""
            install_vcpkg
        fi
        ;;
    Darwin)
        echo -e "${CYAN}检测到 macOS 系统${NC}"
        echo ""
        install_macos
        ;;
    *)
        echo -e "${RED}不支持的操作系统: $OS${NC}"
        echo "请手动安装依赖或使用 vcpkg"
        exit 1
        ;;
esac

# ============================================================================
# 验证安装
# ============================================================================
echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}  验证安装${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""

echo -n "CMake: "
if command -v cmake &> /dev/null; then
    cmake --version | head -1
else
    echo -e "${RED}未找到${NC}"
fi

echo -n "pkg-config curl: "
if pkg-config --exists libcurl 2>/dev/null; then
    echo -e "${GREEN}OK${NC} ($(pkg-config --modversion libcurl))"
else
    echo -e "${YELLOW}未通过 pkg-config 检测 (可能仍可用)${NC}"
fi

# ============================================================================
# 构建说明
# ============================================================================
echo ""
echo -e "${CYAN}========================================${NC}"
echo -e "${GREEN}  安装完成!${NC}"
echo -e "${CYAN}========================================${NC}"
echo ""
echo "现在可以构建项目:"
echo ""
echo "  cd $PROJECT_ROOT"
echo "  mkdir build && cd build"
echo "  cmake .."
echo "  cmake --build ."
echo ""
echo "或使用构建脚本:"
echo "  ./Scripts/build.sh"
echo ""

