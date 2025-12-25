// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"
#include "Core/Public/CrawlerConfig.h"

namespace LetNewsTool
{
    /**
     * FApplicationConfig - 应用配置
     */
    struct LNT_API FApplicationConfig
    {
        /** 配置文件路径 */
        FString ConfigPath = "Config/DefaultCrawler.json";

        /** 平台配置路径 */
        FString PlatformConfigPath = "Config/DefaultPlatforms.json";

        /** 存储配置路径 */
        FString StorageConfigPath = "Config/DefaultStorage.json";

        /** 是否以守护进程模式运行 */
        bool bDaemonMode = false;

        /** 是否启用CLI交互 */
        bool bEnableCli = true;

        /** PID文件路径 */
        FString PidFilePath = "Data/crawler.pid";
    };

    /**
 * FCommandLineArgs - 命令行参数
 */
    struct LNT_API FCommandLineArgs
    {
        /** 配置文件路径 */
        TOptional<FString> ConfigPath;

        /** 指定抓取平台 */
        TOptional<EPlatformType> Platform;

        /** 立即抓取 */
        bool bCrawlNow = false;

        /** 守护进程模式 */
        bool bDaemon = false;

        /** 显示帮助 */
        bool bHelp = false;

        /** 显示版本 */
        bool bVersion = false;

        /** 日志级别 */
        TOptional<ELogLevel> LogLevel;

        /** 解析命令行参数 */
        static FCommandLineArgs Parse(int argc, char *argv[]);

        /** 打印帮助信息 */
        static void PrintHelp();

        /** 打印版本信息 */
        static void PrintVersion();
    };

    /**
 * FApplication - 应用程序主类
 */
    class LNT_API FApplication
    {
    public:
        /** 单例获取 */
        static FApplication &Get();

        /**
     * 初始化应用
     * @param argc 命令行参数数量
     * @param argv 命令行参数
     * @return 是否成功
     */
        bool Initialize(int argc, char *argv[]);

        /**
     * 运行应用
     * @return 退出码
     */
        int Run();

        /**
     * 关闭应用
     */
        void Shutdown();

        /**
     * 请求退出
     */
        void RequestExit() { bExitRequested = true; }

        /**
     * 是否已请求退出
     */
        bool IsExitRequested() const { return bExitRequested; }

        /**
     * 获取应用配置
     */
        const FApplicationConfig &GetConfig() const { return AppConfig; }

        /**
     * 获取爬虫配置
     */
        const FCrawlerConfig &GetCrawlerConfig() const { return CrawlerConfig; }

    private:
        FApplication() = default;

        ~FApplication() = default;

        FApplication(const FApplication &) = delete;

        FApplication &operator=(const FApplication &) = delete;

        /** 加载配置 */
        bool LoadConfigs();

        /** 初始化子系统 */
        bool InitializeSubsystems();

        /** 注册平台适配器 */
        void RegisterPlatformAdapters();

        /** 设置信号处理 */
        void SetupSignalHandlers();

        /** 主循环 */
        void MainLoop();

        /** CLI交互循环 */
        void CliLoop();

        /** 处理CLI命令 */
        void HandleCliCommand(const FString &Command);

        /** 写入PID文件 */
        bool WritePidFile();

        /** 删除PID文件 */
        void RemovePidFile();

    private:
        FApplicationConfig AppConfig;
        FCrawlerConfig CrawlerConfig;
        FCommandLineArgs CmdArgs;

        bool bInitialized = false;
        bool bExitRequested = false;
    };
} // namespace LetNewsTool

// ============================================================================
// 平台适配器注册宏
// ============================================================================

#define REGISTER_PLATFORM_ADAPTER(AdapterClass, PlatformType) \
    namespace { \
        struct F##AdapterClass##Registrar { \
            F##AdapterClass##Registrar() { \
                auto Adapter = std::make_shared<LetNewsTool::AdapterClass>(); \
                LetNewsTool::FCrawlerManager::Get().RegisterPlatform(Adapter); \
            } \
        }; \
        static F##AdapterClass##Registrar G##AdapterClass##Registrar; \
    } // anonymous namespace
