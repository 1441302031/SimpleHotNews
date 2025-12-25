// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Application/Public/Application.h"
#include "Crawler/Public/CrawlerManager.h"
#include "Platform/Public/SinaPlatformAdapter.h"
#include "Storage/Public/IStorageProvider.h"
#include "Core/Public/LogManager.h"
#include "Core/Public/TaskScheduler.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <csignal>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace LetNewsTool
{
    // ============================================================================
    // FCommandLineArgs 实现
    // ============================================================================

    FCommandLineArgs FCommandLineArgs::Parse(int argc, char *argv[])
    {
        FCommandLineArgs Args;

        for (int i = 1; i < argc; ++i)
        {
            FString Arg = argv[i];

            if (Arg == "-h" || Arg == "--help")
            {
                Args.bHelp = true;
            } else if (Arg == "-v" || Arg == "--version")
            {
                Args.bVersion = true;
            } else if (Arg == "-d" || Arg == "--daemon")
            {
                Args.bDaemon = true;
            } else if (Arg == "-n" || Arg == "--now")
            {
                Args.bCrawlNow = true;
            } else if ((Arg == "-c" || Arg == "--config") && i + 1 < argc)
            {
                Args.ConfigPath = argv[++i];
            } else if ((Arg == "-p" || Arg == "--platform") && i + 1 < argc)
            {
                FString Platform = argv[++i];

                if (Platform == "sina")
                    Args.Platform = EPlatformType::Sina;
                else if (Platform == "tencent")
                    Args.Platform = EPlatformType::Tencent;
                else if (Platform == "netease")
                    Args.Platform = EPlatformType::NetEase;
                else if (Platform == "toutiao")
                    Args.Platform = EPlatformType::Toutiao;
                else if (Platform == "thepaper")
                    Args.Platform = EPlatformType::ThePaper;
            } else if ((Arg == "-l" || Arg == "--log-level") && i + 1 < argc)
            {
                FString Level = argv[++i];

                if (Level == "debug")
                    Args.LogLevel = ELogLevel::Debug;
                else if (Level == "info")
                    Args.LogLevel = ELogLevel::Info;
                else if (Level == "warning")
                    Args.LogLevel = ELogLevel::Warning;
                else if (Level == "error")
                    Args.LogLevel = ELogLevel::Error;
            }
        }

        return Args;
    }

    void FCommandLineArgs::PrintHelp()
    {
        std::cout << R"(
用法: LetNewsTool [选项]

选项:
  -h, --help              显示帮助信息
  -v, --version           显示版本信息
  -c, --config <path>     指定配置文件路径
  -p, --platform <name>   指定抓取平台
                          可选: sina, tencent, netease, toutiao, thepaper
  -n, --now               立即执行一次抓取后退出
  -d, --daemon            以守护进程模式运行
  -l, --log-level <level> 日志级别
                          可选: debug, info, warning, error

示例:
  LetNewsTool                           # 正常运行（定时抓取）
  LetNewsTool -n                        # 抓取一次后退出
  LetNewsTool -p sina -n                # 只抓取新浪新闻一次
  LetNewsTool -c my_config.json         # 使用自定义配置
  LetNewsTool -d                        # 守护进程模式

)" << std::endl;
    }

    void FCommandLineArgs::PrintVersion()
    {
        std::cout << "LetNewsTool 热点新闻爬虫 v1.0.0" << std::endl;
        std::cout << "Copyright (c) 2024 LetNewsTool" << std::endl;
        std::cout << "基于 C++20 标准开发" << std::endl;
    }

    // ============================================================================
    // FApplication 实现
    // ============================================================================

    FApplication &FApplication::Get()
    {
        static FApplication Instance;
        return Instance;
    }

    bool FApplication::Initialize(int argc, char *argv[])
    {
        if (bInitialized)
        {
            return true;
        }

        // 解析命令行参数
        CmdArgs = FCommandLineArgs::Parse(argc, argv);

        // 处理帮助和版本
        if (CmdArgs.bHelp)
        {
            FCommandLineArgs::PrintHelp();
            return false;
        }

        if (CmdArgs.bVersion)
        {
            FCommandLineArgs::PrintVersion();
            return false;
        }

        // 初始化日志系统
        FLogConfig LogConfig;
        LogConfig.Level = CmdArgs.LogLevel.value_or(ELogLevel::Info);
        LogConfig.LogPath = "Data/Logs";
        LogConfig.bLogToConsole = !CmdArgs.bDaemon;
        LogConfig.bLogToFile = true;
        LogConfig.bAsyncWrite = true;

        if (!FLogManager::Get().Initialize(LogConfig))
        {
            std::cerr << "[ERROR] 日志系统初始化失败" << std::endl;
            return false;
        }

        LNT_LOG_INFO("========================================");
        LNT_LOG_INFO("  热点新闻爬虫 v1.0.0 启动中...");
        LNT_LOG_INFO("========================================");

        // 加载配置
        if (!LoadConfigs())
        {
            return false;
        }

        // 应用命令行覆盖
        if (CmdArgs.LogLevel.has_value())
        {
            CrawlerConfig.LogLevel = CmdArgs.LogLevel.value();
            FLogManager::Get().SetLevel(CmdArgs.LogLevel.value());
        }

        AppConfig.bDaemonMode = CmdArgs.bDaemon;

        // 初始化子系统
        if (!InitializeSubsystems())
        {
            return false;
        }

        // 注册平台适配器
        RegisterPlatformAdapters();

        // 设置信号处理
        SetupSignalHandlers();

        // 写入 PID 文件（守护进程模式）
        if (CmdArgs.bDaemon)
        {
            WritePidFile();
        }

        bInitialized = true;

        LNT_LOG_INFO("应用初始化完成");

        return true;
    }

    int FApplication::Run()
    {
        if (!bInitialized)
        {
            return 1;
        }

        // 立即抓取模式
        if (CmdArgs.bCrawlNow)
        {
            LNT_LOG_INFO("执行单次抓取...");

            if (CmdArgs.Platform.has_value())
            {
                FCrawlerManager::Get().CrawlNow(CmdArgs.Platform.value());
            } else
            {
                FCrawlerManager::Get().CrawlAllNow();
            }

            // 刷新存储
            if (auto *Provider = FStorageManager::Get().GetProvider())
            {
                Provider->Flush();
            }

            // 输出统计
            LNT_LOG_INFO("{}", FCrawlerManager::Get().ExportStatsReport());

            return 0;
        }

        // 正常运行模式
        LNT_LOG_INFO("爬虫开始运行...");

        FCrawlerManager::Get().Start();

        if (AppConfig.bDaemonMode)
        {
            // 守护进程模式：主循环
            MainLoop();
        } else
        {
            // 交互模式：CLI 循环
            CliLoop();
        }

        return 0;
    }

    void FApplication::Shutdown()
    {
        if (!bInitialized)
        {
            return;
        }

        LNT_LOG_INFO("应用关闭中...");

        // 停止爬虫
        FCrawlerManager::Get().Shutdown();

        // 删除 PID 文件
        if (AppConfig.bDaemonMode)
        {
            RemovePidFile();
        }

        LNT_LOG_INFO("应用已关闭");

        // 关闭日志
        FLogManager::Get().Shutdown();

        bInitialized = false;
    }

    bool FApplication::LoadConfigs()
    {
        // 确定配置文件路径
        FString ConfigPath = CmdArgs.ConfigPath.value_or("Config/DefaultCrawler.json");

        LNT_LOG_INFO("加载配置文件: {}", ConfigPath);

        // 如果配置文件不存在，使用默认配置
        if (!std::filesystem::exists(ConfigPath))
        {
            LNT_LOG_WARNING("配置文件不存在，使用默认配置");
            CrawlerConfig = FCrawlerConfig::GetDefault();

            // 保存默认配置
            CrawlerConfig.SaveToFile(ConfigPath);

            return true;
        }

        // 加载配置
        auto LoadedConfig = FCrawlerConfig::LoadFromFile(ConfigPath);

        if (!LoadedConfig.has_value())
        {
            LNT_LOG_ERROR("配置文件加载失败: {}", ConfigPath);
            return false;
        }

        CrawlerConfig = LoadedConfig.value();

        // 验证配置
        if (!CrawlerConfig.Validate())
        {
            LNT_LOG_ERROR("配置验证失败");
            return false;
        }

        LNT_LOG_INFO("配置加载成功");

        return true;
    }

    bool FApplication::InitializeSubsystems()
    {
        LNT_LOG_INFO("初始化子系统...");

        // 创建数据目录
        std::filesystem::create_directories(CrawlerConfig.StoragePath);
        std::filesystem::create_directories(CrawlerConfig.LogPath);
        std::filesystem::create_directories(CrawlerConfig.CachePath);

        // 初始化爬虫管理器
        if (!FCrawlerManager::Get().Initialize(CrawlerConfig))
        {
            LNT_LOG_ERROR("爬虫管理器初始化失败");
            return false;
        }

        // 设置回调
        FCrawlerManager::Get().SetOnCrawlComplete(
            [](const FNewsItemList &Result)
            {
                LNT_LOG_DEBUG("抓取完成回调: {} 条新闻", Result.Items.size());
            });

        FCrawlerManager::Get().SetOnStatusChanged(
            [](ECrawlerStatus Status)
            {
                const char *StatusStr = "Unknown";
                switch (Status)
                {
                    case ECrawlerStatus::Idle: StatusStr = "空闲";
                        break;
                    case ECrawlerStatus::Running: StatusStr = "运行中";
                        break;
                    case ECrawlerStatus::Paused: StatusStr = "已暂停";
                        break;
                    case ECrawlerStatus::Stopping: StatusStr = "停止中";
                        break;
                    case ECrawlerStatus::Error: StatusStr = "错误";
                        break;
                }
                LNT_LOG_INFO("爬虫状态变更: {}", StatusStr);
            });

        FCrawlerManager::Get().SetOnAlert(
            [](const FString &Type, const FString &Message)
            {
                LNT_LOG_WARNING("告警 [{}]: {}", Type, Message);
            });

        return true;
    }

    void FApplication::RegisterPlatformAdapters()
    {
        LNT_LOG_INFO("注册平台适配器...");

        // 如果指定了平台，只注册该平台
        if (CmdArgs.Platform.has_value())
        {
            auto Adapter = FPlatformAdapterFactory::Create(CmdArgs.Platform.value());
            if (Adapter)
            {
                FCrawlerManager::Get().RegisterPlatform(Adapter);
            }
            return;
        }

        // 注册所有平台
        FCrawlerManager::Get().RegisterPlatform(std::make_shared<FSinaPlatformAdapter>());
        FCrawlerManager::Get().RegisterPlatform(std::make_shared<FTencentPlatformAdapter>());
        FCrawlerManager::Get().RegisterPlatform(std::make_shared<FNetEasePlatformAdapter>());
        FCrawlerManager::Get().RegisterPlatform(std::make_shared<FToutiaoPlatformAdapter>());
        FCrawlerManager::Get().RegisterPlatform(std::make_shared<FThePaperPlatformAdapter>());

        LNT_LOG_INFO("已注册 {} 个平台",
                     FCrawlerManager::Get().GetRegisteredPlatforms().size());
    }

    void FApplication::SetupSignalHandlers()
    {
        // 信号处理在 main.cpp 中设置
    }

    void FApplication::MainLoop()
    {
        LNT_LOG_INFO("进入主循环（守护进程模式）");

        while (!bExitRequested)
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    void FApplication::CliLoop()
    {
        std::cout << "\n输入 'help' 查看可用命令，输入 'quit' 退出\n" << std::endl;

        while (!bExitRequested)
        {
            std::cout << "crawler> ";
            std::cout.flush();

            FString Command;
            if (!std::getline(std::cin, Command))
            {
                break;
            }

            // 去除首尾空格
            while (!Command.empty() && std::isspace(Command.front()))
                Command.erase(Command.begin());
            while (!Command.empty() && std::isspace(Command.back()))
                Command.pop_back();

            if (Command.empty())
            {
                continue;
            }

            HandleCliCommand(Command);
        }
    }

    void FApplication::HandleCliCommand(const FString &Command)
    {
        if (Command == "help" || Command == "h" || Command == "?")
        {
            std::cout << R"(
可用命令:
  help, h, ?     - 显示帮助信息
  status, s      - 显示当前状态
  stats          - 显示统计信息
  crawl, c       - 立即执行一次抓取
  crawl <平台>   - 抓取指定平台 (sina/tencent/netease/toutiao/thepaper)
  pause          - 暂停爬虫
  resume         - 恢复爬虫
  reload         - 重新加载配置
  quit, exit, q  - 退出程序

)" << std::endl;
        } else if (Command == "status" || Command == "s")
        {
            auto Status = FCrawlerManager::Get().GetStatus();
            const char *StatusStr = "Unknown";
            switch (Status)
            {
                case ECrawlerStatus::Idle: StatusStr = "空闲";
                    break;
                case ECrawlerStatus::Running: StatusStr = "运行中";
                    break;
                case ECrawlerStatus::Paused: StatusStr = "已暂停";
                    break;
                case ECrawlerStatus::Stopping: StatusStr = "停止中";
                    break;
                case ECrawlerStatus::Error: StatusStr = "错误";
                    break;
            }

            std::cout << "当前状态: " << StatusStr << std::endl;
            std::cout << "已注册平台: " << FCrawlerManager::Get().GetRegisteredPlatforms().size() << std::endl;
        } else if (Command == "stats")
        {
            std::cout << FCrawlerManager::Get().ExportStatsReport() << std::endl;
        } else if (Command == "crawl" || Command == "c")
        {
            std::cout << "开始抓取所有平台..." << std::endl;
            FCrawlerManager::Get().CrawlAllNow();
            std::cout << "抓取完成" << std::endl;
        } else if (Command.find("crawl ") == 0)
        {
            FString Platform = Command.substr(6);
            EPlatformType Type = EPlatformType::Unknown;

            if (Platform == "sina") Type = EPlatformType::Sina;
            else if (Platform == "tencent") Type = EPlatformType::Tencent;
            else if (Platform == "netease") Type = EPlatformType::NetEase;
            else if (Platform == "toutiao") Type = EPlatformType::Toutiao;
            else if (Platform == "thepaper") Type = EPlatformType::ThePaper;

            if (Type != EPlatformType::Unknown)
            {
                std::cout << "开始抓取 " << Platform << "..." << std::endl;
                FCrawlerManager::Get().CrawlNow(Type);
                std::cout << "抓取完成" << std::endl;
            } else
            {
                std::cout << "未知平台: " << Platform << std::endl;
            }
        } else if (Command == "pause")
        {
            FCrawlerManager::Get().Pause();
            std::cout << "爬虫已暂停" << std::endl;
        } else if (Command == "resume")
        {
            FCrawlerManager::Get().Resume();
            std::cout << "爬虫已恢复" << std::endl;
        } else if (Command == "reload")
        {
            FString ConfigPath = CmdArgs.ConfigPath.value_or("Config/DefaultCrawler.json");
            if (FCrawlerManager::Get().ReloadConfig(ConfigPath))
            {
                std::cout << "配置已重新加载" << std::endl;
            } else
            {
                std::cout << "配置重新加载失败" << std::endl;
            }
        } else if (Command == "quit" || Command == "exit" || Command == "q")
        {
            std::cout << "正在退出..." << std::endl;
            RequestExit();
        } else
        {
            std::cout << "未知命令: " << Command << " (输入 'help' 查看帮助)" << std::endl;
        }
    }

    bool FApplication::WritePidFile()
    {
        std::ofstream File(AppConfig.PidFilePath);
        if (!File.is_open())
        {
            return false;
        }

#ifdef _WIN32
        File << GetCurrentProcessId();
#else
        File << getpid();
#endif

        File.close();
        return true;
    }

    void FApplication::RemovePidFile()
    {
        std::filesystem::remove(AppConfig.PidFilePath);
    }
} // namespace LetNewsTool