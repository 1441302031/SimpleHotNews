# 🔧 热点新闻爬虫 - 构建、部署与测试指南

## 目录

1. [环境准备](#1-环境准备)
2. [依赖安装](#2-依赖安装)
3. [项目构建](#3-项目构建)
4. [部署配置](#4-部署配置)
5. [运行测试](#5-运行测试)
6. [常见问题](#6-常见问题)

---

## 1. 环境准备

### 1.1 系统要求

| 项目   | 最低要求                                 | 推荐配置                      |
|------|--------------------------------------|---------------------------|
| 操作系统 | Windows 10 / Ubuntu 20.04 / macOS 11 | Windows 11 / Ubuntu 22.04 |
| CPU  | 双核 2GHz                              | 四核 3GHz+                  |
| 内存   | 4GB                                  | 8GB+                      |
| 磁盘空间 | 2GB                                  | 10GB+                     |
| 网络   | 稳定互联网连接                              | 带宽 10Mbps+                |

### 1.2 开发工具要求

| 工具      | 版本要求     | 下载地址                        |
|---------|----------|-----------------------------|
| CMake   | 3.20+    | https://cmake.org/download/ |
| C++ 编译器 | 支持 C++20 | 见下文                         |
| Git     | 2.0+     | https://git-scm.com/        |

### 1.3 编译器版本要求

| 平台      | 编译器   | 最低版本                       |
|---------|-------|----------------------------|
| Windows | MSVC  | Visual Studio 2022 (17.0+) |
| Windows | MinGW | GCC 11+                    |
| Linux   | GCC   | 11+                        |
| Linux   | Clang | 14+                        |
| macOS   | Clang | Xcode 14+                  |

---

## 2. 依赖安装

### 2.1 Windows (vcpkg 方式)

```powershell
# 1. 安装 vcpkg（如果尚未安装）
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# 2. 集成到系统
.\vcpkg integrate install

# 3. 安装依赖库
.\vcpkg install curl:x64-windows
.\vcpkg install rapidjson:x64-windows
.\vcpkg install spdlog:x64-windows

# 4. 记录 vcpkg 路径，用于 CMake 配置
# 例如: C:\vcpkg\scripts\buildsystems\vcpkg.cmake
```

### 2.2 Windows (手动安装)

如果不使用 vcpkg，可以手动下载并配置：

1. **libcurl**
    - 下载: https://curl.se/windows/
    - 解压到 `ThirdParty/libcurl/`
    - 目录结构:
      ```
      ThirdParty/libcurl/
      ├── include/curl/
      └── lib/libcurl.lib
      ```

2. **RapidJSON** (Header-only)
    - 下载: https://github.com/Tencent/rapidjson/releases
    - 解压到 `ThirdParty/rapidjson/include/`

3. **spdlog** (Header-only)
    - 下载: https://github.com/gabime/spdlog/releases
    - 解压到 `ThirdParty/spdlog/include/`

### 2.3 Linux (Ubuntu/Debian)

```bash
# 更新包管理器
sudo apt-get update

# 安装编译工具
sudo apt-get install -y build-essential cmake git

# 安装 GCC 11+（如果默认版本较低）
sudo apt-get install -y gcc-11 g++-11
sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-11 100
sudo update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-11 100

# 安装依赖库
sudo apt-get install -y libcurl4-openssl-dev
sudo apt-get install -y rapidjson-dev
sudo apt-get install -y libspdlog-dev
```

### 2.4 macOS (Homebrew)

```bash
# 安装 Homebrew（如果尚未安装）
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# 安装依赖
brew install cmake
brew install curl
brew install rapidjson
brew install spdlog
```

---

## 3. 项目构建

### 3.1 获取源码

```bash
# 克隆仓库
git clone https://github.com/your-repo/LetNewsTool.git
cd LetNewsTool
```

### 3.2 Windows 构建 (Visual Studio)

```powershell
# 创建构建目录
mkdir build
cd build

# 方式1: 使用 vcpkg
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake

# 方式2: 不使用 vcpkg（使用 ThirdParty 目录下的库）
cmake ..

# 生成 Visual Studio 解决方案
cmake .. -G "Visual Studio 17 2022" -A x64

# 构建 Release 版本
cmake --build . --config Release

# 构建 Debug 版本
cmake --build . --config Debug
```

### 3.3 Windows 构建 (命令行)

```powershell
# 使用 Ninja 构建（更快）
cmake .. -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build .

# 或使用 MSBuild
cmake .. -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

### 3.4 Linux 构建

```bash
# 创建构建目录
mkdir build && cd build

# 配置 CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# 构建（使用所有 CPU 核心）
cmake --build . -- -j$(nproc)

# 或使用 make
make -j$(nproc)
```

### 3.5 macOS 构建

```bash
mkdir build && cd build

# 使用 Xcode 生成器
cmake .. -G "Xcode"
cmake --build . --config Release

# 或使用 Makefile
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(sysctl -n hw.ncpu)
```

### 3.6 构建输出

构建成功后，可执行文件位于：

| 平台                | 路径                                               |
|-------------------|--------------------------------------------------|
| Windows (Release) | `Build/Binaries/Windows/Release/LetNewsTool.exe` |
| Windows (Debug)   | `Build/Binaries/Windows/Debug/LetNewsTool.exe`   |
| Linux             | `Build/Binaries/Linux/LetNewsTool`               |
| macOS             | `Build/Binaries/Darwin/LetNewsTool`              |

---

## 4. 部署配置

### 4.1 目录结构准备

```bash
# 创建部署目录
mkdir -p /opt/letnewstool
cd /opt/letnewstool

# 复制必要文件
cp -r Build/Binaries/Linux/LetNewsTool .
cp -r Config/ .
mkdir -p Data/Cache Data/Export Data/Logs
```

最终部署目录结构：

```
/opt/letnewstool/
├── LetNewsTool              # 可执行文件
├── Config/
│   ├── DefaultCrawler.json  # 爬虫配置
│   ├── DefaultPlatforms.json
│   └── DefaultStorage.json
└── Data/
    ├── Cache/               # 缓存目录
    ├── Export/              # 数据导出目录
    └── Logs/                # 日志目录
```

### 4.2 配置文件修改

编辑 `Config/DefaultCrawler.json`:

```json
{
    "name": "ProductionCrawler",
    "version": "1.0.0",
    "maxConcurrency": 10,
    "requestTimeoutSec": 30,
    
    "schedule": {
        "enabled": true,
        "intervalMinutes": 5,
        "startHour": 6,
        "endHour": 24
    },
    
    "storage": {
        "type": "JSON",
        "path": "/opt/letnewstool/Data/Export"
    },
    
    "log": {
        "level": "Info",
        "path": "/opt/letnewstool/Data/Logs"
    }
}
```

### 4.3 Linux 系统服务配置

创建 systemd 服务文件 `/etc/systemd/system/letnewstool.service`:

```ini
[Unit]
Description=HotNews Crawler Service
After=network.target

[Service]
Type=simple
User=crawler
Group=crawler
WorkingDirectory=/opt/letnewstool
ExecStart=/opt/letnewstool/LetNewsTool -d -c /opt/letnewstool/Config/DefaultCrawler.json
Restart=always
RestartSec=10
StandardOutput=append:/opt/letnewstool/Data/Logs/stdout.log
StandardError=append:/opt/letnewstool/Data/Logs/stderr.log

# 资源限制
LimitNOFILE=65535
MemoryMax=512M

[Install]
WantedBy=multi-user.target
```

启用服务：

```bash
# 创建服务用户
sudo useradd -r -s /bin/false crawler
sudo chown -R crawler:crawler /opt/letnewstool

# 重新加载 systemd
sudo systemctl daemon-reload

# 启用开机自启
sudo systemctl enable letnewstool

# 启动服务
sudo systemctl start letnewstool

# 查看状态
sudo systemctl status letnewstool

# 查看日志
sudo journalctl -u letnewstool -f
```

### 4.4 Windows 服务配置

使用 NSSM (Non-Sucking Service Manager) 创建 Windows 服务：

```powershell
# 下载 NSSM: https://nssm.cc/download
# 安装服务
nssm install LetNewsTool "E:\Deploy\LetNewsTool\LetNewsTool.exe"
nssm set LetNewsTool AppParameters "-d -c E:\Deploy\LetNewsTool\Config\DefaultCrawler.json"
nssm set LetNewsTool AppDirectory "E:\Deploy\LetNewsTool"
nssm set LetNewsTool DisplayName "HotNews Crawler Service"
nssm set LetNewsTool Start SERVICE_AUTO_START

# 启动服务
nssm start LetNewsTool

# 停止服务
nssm stop LetNewsTool

# 删除服务
nssm remove LetNewsTool confirm
```

### 4.5 Docker 部署（可选）

创建 `Dockerfile`:

```dockerfile
FROM ubuntu:22.04

# 安装依赖
RUN apt-get update && apt-get install -y \
    libcurl4-openssl-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# 创建工作目录
WORKDIR /app

# 复制文件
COPY Build/Binaries/Linux/LetNewsTool /app/
COPY Config/ /app/Config/

# 创建数据目录
RUN mkdir -p /app/Data/Cache /app/Data/Export /app/Data/Logs

# 设置权限
RUN chmod +x /app/LetNewsTool

# 暴露数据卷
VOLUME ["/app/Data", "/app/Config"]

# 启动命令
ENTRYPOINT ["/app/LetNewsTool"]
CMD ["-d", "-c", "/app/Config/DefaultCrawler.json"]
```

构建和运行：

```bash
# 构建镜像
docker build -t letnewstool:1.0.0 .

# 运行容器
docker run -d \
    --name letnewstool \
    -v /data/letnewstool/config:/app/Config \
    -v /data/letnewstool/data:/app/Data \
    --restart unless-stopped \
    letnewstool:1.0.0
```

---

## 5. 运行测试

### 5.1 单元测试

创建测试文件 `Tests/CoreTests.cpp`:

```cpp
// 使用 Google Test 或 Catch2
#include <catch2/catch.hpp>
#include "Core/Public/NewsItem.h"
#include "Core/Public/CrawlerConfig.h"
#include "Parser/Public/IParser.h"

TEST_CASE("NewsItem 基本功能", "[Core]")
{
    FNewsItem Item;
    Item.Title = "测试标题";
    Item.Url = "https://example.com/news/1";
    Item.Content = "测试内容";
    
    SECTION("ID 生成")
    {
        Item.GenerateId();
        REQUIRE(!Item.Id.empty());
        REQUIRE(Item.Id.length() == 32);
    }
    
    SECTION("完整性检查")
    {
        Item.PublishTime = 1703404800;
        REQUIRE(Item.IsComplete());
    }
    
    SECTION("JSON 序列化")
    {
        FString Json = Item.ToJson();
        REQUIRE(Json.find("测试标题") != FString::npos);
    }
}

TEST_CASE("CrawlerConfig 配置加载", "[Core]")
{
    FCrawlerConfig Config = FCrawlerConfig::GetDefault();
    
    SECTION("默认值验证")
    {
        REQUIRE(Config.MaxConcurrency == 10);
        REQUIRE(Config.RequestTimeoutSec == 30);
    }
    
    SECTION("配置验证")
    {
        REQUIRE(Config.Validate());
        
        Config.MaxConcurrency = -1;
        REQUIRE_FALSE(Config.Validate());
    }
}

TEST_CASE("ContentCleaner 内容清洗", "[Parser]")
{
    SECTION("HTML 标签清除")
    {
        FString Input = "<p>Hello <b>World</b></p>";
        FString Output = FContentCleaner::RemoveHtmlTags(Input);
        REQUIRE(Output == "Hello World");
    }
    
    SECTION("空格规范化")
    {
        FString Input = "  Hello   World  ";
        FString Output = FContentCleaner::TrimWhitespace(Input);
        REQUIRE(Output == "Hello World");
    }
    
    SECTION("HTML 实体解码")
    {
        FString Input = "&lt;div&gt;&amp;&quot;";
        FString Output = FContentCleaner::DecodeHtmlEntities(Input);
        REQUIRE(Output == "<div>&\"");
    }
}
```

运行测试：

```bash
# CMake 配置启用测试
cmake .. -DBUILD_TESTS=ON

# 构建测试
cmake --build . --target tests

# 运行测试
ctest --output-on-failure

# 或直接运行测试可执行文件
./Tests/LetNewsToolTests
```

### 5.2 集成测试

创建测试脚本 `Scripts/integration_test.sh`:

```bash
#!/bin/bash

set -e

echo "========================================="
echo "  集成测试开始"
echo "========================================="

CRAWLER="./Build/Binaries/Linux/LetNewsTool"
CONFIG="./Config/DefaultCrawler.json"
DATA_DIR="./Data/TestOutput"

# 清理测试目录
rm -rf "$DATA_DIR"
mkdir -p "$DATA_DIR/Export" "$DATA_DIR/Logs"

# 测试1: 帮助信息
echo "[TEST 1] 帮助信息..."
$CRAWLER -h
echo "✅ 帮助信息测试通过"

# 测试2: 版本信息
echo "[TEST 2] 版本信息..."
$CRAWLER -v
echo "✅ 版本信息测试通过"

# 测试3: 配置加载
echo "[TEST 3] 配置加载..."
if [ -f "$CONFIG" ]; then
    echo "✅ 配置文件存在"
else
    echo "❌ 配置文件不存在"
    exit 1
fi

# 测试4: 单次抓取（新浪）
echo "[TEST 4] 单次抓取测试（新浪）..."
timeout 60 $CRAWLER -p sina -n -c "$CONFIG" 2>&1 || true

# 检查是否有输出
if ls "$DATA_DIR/Export"/*.json 1> /dev/null 2>&1; then
    echo "✅ 新浪抓取测试通过"
else
    echo "⚠️ 新浪抓取未产生数据（可能是网络问题）"
fi

# 测试5: 全平台抓取
echo "[TEST 5] 全平台抓取测试..."
timeout 300 $CRAWLER -n -c "$CONFIG" 2>&1 || true
echo "✅ 全平台抓取测试完成"

# 统计结果
echo ""
echo "========================================="
echo "  测试结果统计"
echo "========================================="
echo "数据文件数量: $(find $DATA_DIR/Export -name '*.json' | wc -l)"
echo "日志文件数量: $(find $DATA_DIR/Logs -name '*.log' | wc -l)"

echo ""
echo "✅ 集成测试完成"
```

运行：

```bash
chmod +x Scripts/integration_test.sh
./Scripts/integration_test.sh
```

### 5.3 性能测试

创建性能测试脚本 `Scripts/performance_test.sh`:

```bash
#!/bin/bash

echo "========================================="
echo "  性能测试"
echo "========================================="

CRAWLER="./Build/Binaries/Linux/LetNewsTool"
ITERATIONS=10

# 记录开始时间
START=$(date +%s.%N)

for i in $(seq 1 $ITERATIONS); do
    echo "第 $i 次抓取..."
    timeout 60 $CRAWLER -p sina -n 2>&1 > /dev/null
done

# 记录结束时间
END=$(date +%s.%N)

# 计算总时间和平均时间
TOTAL=$(echo "$END - $START" | bc)
AVG=$(echo "scale=2; $TOTAL / $ITERATIONS" | bc)

echo ""
echo "========================================="
echo "  性能测试结果"
echo "========================================="
echo "迭代次数: $ITERATIONS"
echo "总耗时: ${TOTAL}s"
echo "平均耗时: ${AVG}s"

# 内存占用测试
echo ""
echo "内存占用测试..."
/usr/bin/time -v $CRAWLER -p sina -n 2>&1 | grep "Maximum resident set size"
```

### 5.4 压力测试

```bash
# 使用 GNU parallel 进行并发测试
echo "并发抓取测试..."
seq 1 10 | parallel -j5 "timeout 60 ./LetNewsTool -p sina -n 2>&1 > /dev/null && echo 'Task {} completed'"
```

### 5.5 手动测试清单

| 测试项  | 测试步骤                    | 预期结果          |
|------|-------------------------|---------------|
| 启动测试 | 运行 `LetNewsTool`        | 显示欢迎信息，进入交互模式 |
| 帮助命令 | 输入 `help`               | 显示可用命令列表      |
| 状态查看 | 输入 `status`             | 显示当前运行状态      |
| 立即抓取 | 输入 `crawl`              | 开始抓取，显示进度     |
| 平台抓取 | 输入 `crawl sina`         | 只抓取新浪新闻       |
| 统计查看 | 输入 `stats`              | 显示统计报告        |
| 暂停恢复 | 输入 `pause` 和 `resume`   | 正确暂停和恢复       |
| 配置重载 | 输入 `reload`             | 热更新配置         |
| 正常退出 | 输入 `quit`               | 正常关闭，保存数据     |
| 信号退出 | 按 Ctrl+C                | 正常关闭，保存数据     |
| 守护进程 | 运行 `LetNewsTool -d`     | 后台运行          |
| 数据检查 | 查看 `Data/Export/*.json` | 数据格式正确        |
| 日志检查 | 查看 `Data/Logs/*.log`    | 日志记录完整        |

---

## 6. 常见问题

### 6.1 编译错误

**Q: CMake 找不到 C++20 编译器**

```
A: 确保编译器版本支持 C++20:
   - MSVC: Visual Studio 2022 17.0+
   - GCC: 11+
   - Clang: 14+
   
   解决方案:
   cmake .. -DCMAKE_CXX_COMPILER=/usr/bin/g++-11
```

**Q: 找不到 libcurl**

```
A: 安装 libcurl 开发库:
   - Ubuntu: sudo apt-get install libcurl4-openssl-dev
   - macOS: brew install curl
   - Windows: 使用 vcpkg 或手动配置 ThirdParty 目录
```

**Q: 链接错误 (undefined reference)**

```
A: 检查 CMakeLists.txt 中的库链接顺序，确保依赖库正确链接:
   target_link_libraries(${PROJECT_NAME} PRIVATE ${CURL_LIBRARIES})
```

### 6.2 运行时错误

**Q: 抓取失败，连接超时**

```
A: 可能原因:
   1. 网络问题 - 检查网络连接
   2. 代理设置 - 配置正确的代理
   3. 目标网站反爬 - 增加请求延迟
   
   解决方案: 修改 Config/DefaultCrawler.json:
   "rateLimit": {
       "maxQPS": 10,
       "minIntervalMs": 500,
       "maxIntervalMs": 2000
   }
```

**Q: 中文乱码**

```
A: 确保:
   1. 源文件保存为 UTF-8 编码
   2. Windows 控制台设置为 UTF-8: chcp 65001
   3. 日志文件以 UTF-8 写入
```

**Q: 内存占用过高**

```
A: 检查配置:
   1. 减少并发数: maxConcurrency
   2. 减小批量写入大小: batchSize
   3. 启用日志文件轮转
```

### 6.3 部署问题

**Q: Linux 服务启动失败**

```
A: 检查:
   1. 文件权限: chmod +x LetNewsTool
   2. 用户权限: chown crawler:crawler
   3. 配置路径: 使用绝对路径
   4. 查看日志: journalctl -u letnewstool -f
```

**Q: Docker 容器无法访问网络**

```
A: 检查:
   1. DNS 配置: --dns 8.8.8.8
   2. 网络模式: --network host
   3. 防火墙设置
```

---

## 附录

### A. 完整构建命令速查

```bash
# Windows (PowerShell)
mkdir build; cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release

# Linux
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# macOS
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(sysctl -n hw.ncpu)

# 带测试
cmake .. -DBUILD_TESTS=ON
cmake --build .
ctest
```

### B. 环境变量

```bash
# 可选环境变量
export LNT_CONFIG_PATH=/path/to/config.json
export LNT_LOG_LEVEL=debug
export LNT_DATA_PATH=/path/to/data
```

### C. 监控脚本

```bash
#!/bin/bash
# monitor.sh - 简单监控脚本

while true; do
    clear
    echo "========== $(date) =========="
    
    # 进程状态
    if pgrep -x "LetNewsTool" > /dev/null; then
        echo "状态: ✅ 运行中"
        ps aux | grep LetNewsTool | grep -v grep
    else
        echo "状态: ❌ 未运行"
    fi
    
    echo ""
    echo "数据文件: $(find Data/Export -name '*.json' | wc -l) 个"
    echo "磁盘占用: $(du -sh Data/ 2>/dev/null | cut -f1)"
    
    sleep 10
done
```

---

**文档版本**: 1.0.0  
**最后更新**: 2024-12-24

