// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

/**
 * 热点新闻爬虫 - 主入口
 * 
 * 基于 C++20 标准实现的高性能热点新闻爬虫
 * 支持新浪、腾讯、网易、今日头条、澎湃新闻等主流平台
 */

#include <iostream>
#include <csignal>

#include "Source/Application/Public/Application.h"
#include "Source/Core/Public/LogManager.h"

// ============================================================================
// 全局信号处理
// ============================================================================
namespace
{
    /** Signal status flag */
    volatile std::sig_atomic_t GSignalStatus = 0;

    /** Signal handler function */
    void SignalHandler(int Signal)
    {
        GSignalStatus = Signal;
        LetNewsTool::FApplication::Get().RequestExit();
    }
} // anonymous namespace

// ============================================================================
// 主入口
// ============================================================================
int main(int argc, char *argv[])
{
    // 设置信号处理
    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    // 控制台输出编码（Windows）
#ifdef _WIN32
    std::system("chcp 65001 > nul");
#endif

    std::cout << R"(
    ╔═══════════════════════════════════════════════════════════╗
    ║                                                           ║
    ║     🔥 热点新闻爬虫 (HotNews Crawler) v1.0.0             ║
    ║                                                           ║
    ║     基于 C++20 的高性能新闻抓取工具                       ║
    ║     支持: 新浪 | 腾讯 | 网易 | 头条 | 澎湃                ║
    ║                                                           ║
    ╚═══════════════════════════════════════════════════════════╝
    )" << std::endl;

    // 初始化应用
    LetNewsTool::FApplication &App = LetNewsTool::FApplication::Get();

    if (!App.Initialize(argc, argv))
    {
        std::cerr << "[ERROR] 应用初始化失败，请检查配置文件" << std::endl;
        return 1;
    }

    // 运行应用
    int ExitCode = App.Run();

    // 关闭应用
    App.Shutdown();

    std::cout << "\n[INFO] 爬虫已安全退出，退出码: " << ExitCode << std::endl;

    return ExitCode;
}
