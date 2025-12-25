# 🔥 热点新闻爬虫 (HotNews Crawler)

基于 **C++20** 标准开发的高性能热点新闻爬虫，支持多平台适配、定时抓取、数据清洗与结构化存储。

## 📋 功能特性

### 核心功能

- ✅ **多平台支持**: 新浪、腾讯、网易、今日头条、澎湃新闻
- ✅ **热点识别**: 自动抓取各平台热搜榜/热点榜
- ✅ **内容解析**: 提取标题、正文、热度、发布时间等核心字段
- ✅ **定时抓取**: 支持配置抓取频率和时间段
- ✅ **反爬适配**: User-Agent池、请求延迟随机化、代理池支持

### 数据处理

- ✅ **数据清洗**: 去除HTML标签、特殊字符、冗余空格
- ✅ **自动去重**: 基于URL哈希的新闻去重
- ✅ **多格式存储**: JSON/CSV/XML 本地存储，支持数据库

### 运维特性

- ✅ **日志系统**: 分级日志（DEBUG/INFO/WARN/ERROR）
- ✅ **状态监控**: 实时统计抓取成功率、QPS等指标
- ✅ **热更新配置**: 无需重启即可更新配置
- ✅ **告警机制**: 成功率低于阈值自动告警

## 🏗️ 项目结构

```
LetNewsTool/
├── Build/                      # 构建输出
│   ├── Binaries/               # 可执行文件
│   ├── Intermediate/           # 中间文件
│   └── Logs/                   # 构建日志
├── Config/                     # 配置文件
│   ├── DefaultCrawler.json     # 爬虫主配置
│   ├── DefaultPlatforms.json   # 平台配置
│   └── DefaultStorage.json     # 存储配置
├── Data/                       # 数据目录
│   ├── Cache/                  # 缓存
│   ├── Export/                 # 导出数据
│   └── Logs/                   # 运行日志
├── Source/                     # 源代码
│   ├── Core/                   # 核心模块
│   ├── Network/                # 网络模块
│   ├── Parser/                 # 解析模块
│   ├── Storage/                # 存储模块
│   ├── Platform/               # 平台适配
│   ├── Crawler/                # 爬虫模块
│   └── Application/            # 应用层
├── ThirdParty/                 # 第三方库
├── Tests/                      # 单元测试
├── Docs/                       # 文档
├── Scripts/                    # 脚本
├── CMakeLists.txt              # CMake配置
└── main.cpp                    # 入口文件
```

## 🔧 技术栈

| 组件      | 技术选型        | 说明                 |
|---------|-------------|--------------------|
| 语言标准    | C++20       | 协程、concepts、ranges |
| 构建工具    | CMake 3.20+ | 跨平台构建              |
| HTTP客户端 | libcurl     | 高性能网络请求            |
| JSON解析  | RapidJSON   | 快速JSON解析           |
| 日志系统    | spdlog      | 高性能异步日志            |
| JS引擎    | QuickJS     | 动态页面渲染（可选）         |

## 📦 依赖安装

### Windows (vcpkg)

```powershell
vcpkg install curl:x64-windows
vcpkg install rapidjson:x64-windows
vcpkg install spdlog:x64-windows
```

### Linux (Ubuntu/Debian)

```bash
sudo apt-get install libcurl4-openssl-dev
sudo apt-get install rapidjson-dev
# spdlog 为 header-only，直接使用
```

### macOS (Homebrew)

```bash
brew install curl
brew install rapidjson
brew install spdlog
```

## 🚀 快速开始

### 1. 克隆项目

```bash
git clone https://github.com/your-repo/LetNewsTool.git
cd LetNewsTool
```

### 2. 构建项目

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### 3. 运行爬虫

```bash
# Windows
.\Build\Binaries\Windows\Release\LetNewsTool.exe

# Linux/macOS
./Build/Binaries/Linux/LetNewsTool
```

### 4. 命令行参数

```bash
LetNewsTool [选项]

选项:
  -c, --config <path>     指定配置文件路径
  -p, --platform <name>   指定抓取平台 (sina/tencent/netease/toutiao/thepaper)
  -n, --now               立即执行一次抓取
  -d, --daemon            以守护进程模式运行
  -l, --log-level <level> 日志级别 (debug/info/warning/error)
  -h, --help              显示帮助信息
  -v, --version           显示版本信息
```

## ⚙️ 配置说明

### 爬虫配置 (Config/DefaultCrawler.json)

```json
{
    "maxConcurrency": 10,       // 最大并发数
    "requestTimeoutSec": 30,    // 请求超时(秒)
    "schedule": {
        "enabled": true,
        "intervalMinutes": 5,   // 抓取间隔(分钟)
        "startHour": 8,         // 开始时间(小时)
        "endHour": 22           // 结束时间(小时)
    },
    "rateLimit": {
        "maxQPS": 50,           // 最大QPS
        "randomDelay": true     // 随机延迟
    }
}
```

### 平台配置 (Config/DefaultPlatforms.json)

```json
{
    "platforms": [
        {
            "type": "Sina",
            "displayName": "新浪新闻",
            "enabled": true,
            "hotListUrl": "https://news.sina.com.cn/hotnews/",
            "parserRules": { ... }
        }
    ]
}
```

## 📊 输出示例

### JSON 格式

```json
{
    "id": "a1b2c3d4e5f6...",
    "platform": "Sina",
    "platformName": "新浪新闻",
    "title": "某某重大新闻标题",
    "content": "新闻正文内容...",
    "url": "https://news.sina.com.cn/...",
    "publishTime": 1703404800,
    "crawlTime": 1703405000,
    "hotValue": 1234567,
    "rank": 1
}
```

## 🧪 测试

```bash
cd build
cmake --build . --target tests
ctest --output-on-failure
```

## 📈 性能指标

| 指标     | 目标值    | 说明       |
|--------|--------|----------|
| 并发平台数  | ≥10    | 单节点并发抓取  |
| 单平台QPS | ≥50    | 每秒请求数    |
| 抓取延迟   | ≤3秒    | 非反爬限制场景  |
| 内存占用   | ≤200MB | 正常运行时    |
| 故障率    | ≤0.5%  | 7×24小时运行 |

## 📝 代码规范

本项目遵循 **UnrealEngine 代码规范**：

| 前缀  | 用途      | 示例                                     |
|-----|---------|----------------------------------------|
| `F` | 普通结构体/类 | `FNewsItem`, `FCrawlerConfig`          |
| `I` | 接口类     | `IPlatformAdapter`, `IStorageProvider` |
| `E` | 枚举类型    | `ECrawlerStatus`, `ELogLevel`          |
| `T` | 模板类     | `TArray<T>`, `TSharedPtr<T>`           |
| `b` | 布尔变量    | `bIsRunning`, `bEnabled`               |

## 📄 许可证

MIT License

## 🤝 贡献指南

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 创建 Pull Request

## 📮 联系方式

如有问题或建议，请提交 Issue 或联系维护者。

---

**⚠️ 免责声明**: 本工具仅供学习和研究使用，请遵守相关法律法规及目标网站的使用条款。

