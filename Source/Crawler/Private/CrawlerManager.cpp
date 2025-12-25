// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Crawler/Public/CrawlerManager.h"
#include "Platform/Public/SinaPlatformAdapter.h"
#include "Storage/Public/IStorageProvider.h"
#include "Network/Public/HttpClient.h"
#include "Core/Public/LogManager.h"
#include "Core/Public/TaskScheduler.h"

#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>

namespace LetNewsTool
{
    // ============================================================================
    // FCrawlerManager 实现
    // ============================================================================

    FCrawlerManager &FCrawlerManager::Get()
    {
        static FCrawlerManager Instance;
        return Instance;
    }

    bool FCrawlerManager::Initialize(const FCrawlerConfig &InConfig)
    {
        if (bInitialized)
        {
            return true;
        }

        Config = InConfig;

        // 验证配置
        if (!Config.Validate())
        {
            LNT_LOG_ERROR("爬虫配置验证失败");
            return false;
        }

        // 初始化任务调度器
        if (!FTaskScheduler::Get().Initialize())
        {
            LNT_LOG_ERROR("任务调度器初始化失败");
            return false;
        }

        // 初始化存储管理器
        FStorageConfig StorageConfig;
        StorageConfig.Type = Config.StorageType;
        StorageConfig.Path = Config.StoragePath;
        StorageConfig.bBatchWrite = true;
        StorageConfig.BatchSize = 100;

        if (!FStorageManager::Get().Initialize(StorageConfig))
        {
            LNT_LOG_ERROR("存储管理器初始化失败");
            return false;
        }

        // 初始化异步 HTTP 管理器
        if (!FAsyncHttpManager::Get().Initialize(Config.MaxConcurrency))
        {
            LNT_LOG_ERROR("异步 HTTP 管理器初始化失败");
            return false;
        }

        bInitialized = true;
        CurrentStatus = ECrawlerStatus::Idle;

        LNT_LOG_INFO("爬虫管理器初始化完成");
        LNT_LOG_INFO("  - 最大并发数: {}", Config.MaxConcurrency);
        LNT_LOG_INFO("  - 抓取间隔: {} 分钟", Config.Schedule.IntervalMinutes);
        LNT_LOG_INFO("  - 存储路径: {}", Config.StoragePath);

        return true;
    }

    void FCrawlerManager::Shutdown()
    {
        if (!bInitialized)
        {
            return;
        }

        LNT_LOG_INFO("爬虫管理器关闭中...");

        // 停止运行
        Stop();

        // 关闭子系统
        FAsyncHttpManager::Get().Shutdown();
        FStorageManager::Get().Shutdown();
        FTaskScheduler::Get().Shutdown();

        // 清理平台适配器
        PlatformAdapters.clear();

        bInitialized = false;

        LNT_LOG_INFO("爬虫管理器已关闭");
    }

    void FCrawlerManager::RegisterPlatform(TSharedPtr<IPlatformAdapter> Adapter)
    {
        if (!Adapter)
        {
            return;
        }

        EPlatformType Type = Adapter->GetPlatformType();

        // 检查是否已注册
        for (auto &Pair: PlatformAdapters)
        {
            if (Pair.first == Type)
            {
                Pair.second = Adapter;
                LNT_LOG_INFO("更新平台适配器: {} ({})", Adapter->GetPlatformName(), static_cast<int>(Type));
                return;
            }
        }

        // 添加新适配器
        PlatformAdapters.emplace_back(Type, Adapter);

        LNT_LOG_INFO("注册平台适配器: {} ({})", Adapter->GetPlatformName(), static_cast<int>(Type));
    }

    void FCrawlerManager::UnregisterPlatform(EPlatformType Type)
    {
        auto It = std::remove_if(PlatformAdapters.begin(), PlatformAdapters.end(),
                                 [Type](const auto &Pair) { return Pair.first == Type; });

        if (It != PlatformAdapters.end())
        {
            PlatformAdapters.erase(It, PlatformAdapters.end());
            LNT_LOG_INFO("注销平台适配器: {}", static_cast<int>(Type));
        }
    }

    TSharedPtr<IPlatformAdapter> FCrawlerManager::GetPlatformAdapter(EPlatformType Type) const
    {
        for (const auto &Pair: PlatformAdapters)
        {
            if (Pair.first == Type)
            {
                return Pair.second;
            }
        }
        return nullptr;
    }

    TArray<EPlatformType> FCrawlerManager::GetRegisteredPlatforms() const
    {
        TArray<EPlatformType> Result;
        for (const auto &Pair: PlatformAdapters)
        {
            Result.push_back(Pair.first);
        }
        return Result;
    }

    void FCrawlerManager::Start()
    {
        if (!bInitialized)
        {
            LNT_LOG_ERROR("爬虫管理器未初始化");
            return;
        }

        if (bIsRunning)
        {
            LNT_LOG_WARNING("爬虫已在运行中");
            return;
        }

        bIsRunning = true;
        CurrentStatus = ECrawlerStatus::Running;

        // 触发状态变更回调
        if (OnStatusChanged)
        {
            OnStatusChanged(CurrentStatus);
        }

        // 记录启动时间
        Stats.RunningTimeSec = 0;
        auto StartTime = std::chrono::steady_clock::now();

        LNT_LOG_INFO("爬虫开始运行");

        // 立即执行一次抓取
        CrawlAllNow();

        // 设置定时抓取任务
        if (Config.Schedule.bEnableSchedule)
        {
            int64 IntervalMs = Config.Schedule.IntervalMinutes * 60 * 1000;

            FTaskScheduler::Get().ScheduleRepeat(IntervalMs,
                                                 [this]()
                                                 {
                                                     if (bIsRunning &&CurrentStatus
                                                     
                                                     ==
                                                     ECrawlerStatus::Running
                                                     )
                                                     {
                                                         ScheduleNextCrawl();
                                                     }
                                                 },
                                                 "CrawlerSchedule",
                                                 false);
        }
    }

    void FCrawlerManager::Stop()
    {
        if (!bIsRunning)
        {
            return;
        }

        LNT_LOG_INFO("爬虫停止中...");

        CurrentStatus = ECrawlerStatus::Stopping;

        if (OnStatusChanged)
        {
            OnStatusChanged(CurrentStatus);
        }

        bIsRunning = false;

        // 等待当前任务完成
        FAsyncHttpManager::Get().WaitAll();

        // 刷新存储
        if (auto *Provider = FStorageManager::Get().GetProvider())
        {
            Provider->Flush();
        }

        CurrentStatus = ECrawlerStatus::Idle;

        if (OnStatusChanged)
        {
            OnStatusChanged(CurrentStatus);
        }

        LNT_LOG_INFO("爬虫已停止");
    }

    void FCrawlerManager::Pause()
    {
        if (!bIsRunning || CurrentStatus != ECrawlerStatus::Running)
        {
            return;
        }

        CurrentStatus = ECrawlerStatus::Paused;

        if (OnStatusChanged)
        {
            OnStatusChanged(CurrentStatus);
        }

        LNT_LOG_INFO("爬虫已暂停");
    }

    void FCrawlerManager::Resume()
    {
        if (!bIsRunning || CurrentStatus != ECrawlerStatus::Paused)
        {
            return;
        }

        CurrentStatus = ECrawlerStatus::Running;

        if (OnStatusChanged)
        {
            OnStatusChanged(CurrentStatus);
        }

        LNT_LOG_INFO("爬虫已恢复");
    }

    void FCrawlerManager::CrawlNow(EPlatformType Platform)
    {
        auto Adapter = GetPlatformAdapter(Platform);

        if (!Adapter)
        {
            LNT_LOG_ERROR("未找到平台适配器: {}", static_cast<int>(Platform));
            return;
        }

        LNT_LOG_INFO("开始抓取平台: {}", Adapter->GetPlatformName());

        // 创建抓取任务
        FCrawlerTask Task;
        Task.TaskId = ++Stats.TotalRequests;
        Task.Platform = Platform;
        Task.TaskType = "HotList";
        Task.CreateTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        Task.Status = ECrawlerStatus::Running;

        // 添加随机延迟
        if (Config.RateLimit.bRandomDelay)
        {
            static std::random_device RD;
            static std::mt19937 Gen(RD());
            std::uniform_int_distribution<int> Dist(
                Config.RateLimit.MinIntervalMs,
                Config.RateLimit.MaxIntervalMs);

            std::this_thread::sleep_for(std::chrono::milliseconds(Dist(Gen)));
        }

        // 执行抓取
        Task.StartTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        FNewsItemList Result = Adapter->FetchHotList();

        Task.CompleteTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // 处理结果
        ProcessResult(Platform, Result);

        Task.Status = ECrawlerStatus::Idle;
    }

    void FCrawlerManager::CrawlAllNow()
    {
        if (PlatformAdapters.empty())
        {
            LNT_LOG_WARNING("没有注册任何平台适配器");
            return;
        }

        LNT_LOG_INFO("开始抓取所有平台 ({} 个)", PlatformAdapters.size());

        for (const auto &Pair: PlatformAdapters)
        {
            if (CurrentStatus != ECrawlerStatus::Running)
            {
                break;
            }

            CrawlNow(Pair.first);
        }
    }

    void FCrawlerManager::ProcessResult(EPlatformType Platform, const FNewsItemList &Result)
    {
        // 更新统计
        if (Result.Items.empty())
        {
            ++Stats.FailedRequests;
        } else
        {
            ++Stats.SuccessRequests;
            Stats.TotalNewsCount += Result.Items.size();
            Stats.ValidNewsCount += Result.ValidCount;
        }

        // 计算成功率
        float SuccessRate = Stats.GetSuccessRate();

        // 更新平台成功率
        bool bFound = false;
        for (auto &Pair: Stats.PlatformSuccessRates)
        {
            if (Pair.first == Platform)
            {
                Pair.second = Result.Items.empty() ? 0.0f : 1.0f;
                bFound = true;
                break;
            }
        }
        if (!bFound)
        {
            Stats.PlatformSuccessRates.emplace_back(Platform, Result.Items.empty() ? 0.0f : 1.0f);
        }

        // 存储结果
        if (!Result.Items.empty())
        {
            auto *Provider = FStorageManager::Get().GetProvider();

            if (Provider)
            {
                TArray<FNewsItem> ValidItems;

                for (const auto &Item: Result.Items)
                {
                    if (Item.bIsValid)
                    {
                        // 检查去重
                        if (Config.bEnableDeduplication)
                        {
                            if (Provider->Exists(Item.Id))
                            {
                                ++Stats.DuplicateCount;
                                continue;
                            }
                        }

                        ValidItems.push_back(Item);
                    }
                }

                if (!ValidItems.empty())
                {
                    int32 Saved = Provider->SaveBatch(ValidItems);
                    LNT_LOG_INFO("保存 {} 条新闻（平台: {}）", Saved, static_cast<int>(Platform));
                }
            }
        }

        // 触发完成回调
        if (OnCrawlComplete)
        {
            OnCrawlComplete(Result);
        }

        // 检查告警条件
        CheckAlertConditions();
    }

    void FCrawlerManager::CheckAlertConditions()
    {
        float SuccessRate = Stats.GetSuccessRate();

        if (SuccessRate < Config.AlertThreshold && Stats.TotalRequests > 5)
        {
            FString AlertMessage = "抓取成功率低于阈值: " +
                                   std::to_string(static_cast<int>(SuccessRate * 100)) + "% < " +
                                   std::to_string(static_cast<int>(Config.AlertThreshold * 100)) + "%";

            LNT_LOG_WARNING("{}", AlertMessage);

            if (OnAlert)
            {
                OnAlert("LowSuccessRate", AlertMessage);
            }
        }
    }

    void FCrawlerManager::ScheduleNextCrawl()
    {
        // 检查是否在工作时间
        auto Now = std::chrono::system_clock::now();
        auto TimeT = std::chrono::system_clock::to_time_t(Now);
        std::tm TM;

#ifdef _WIN32
        localtime_s(&TM, &TimeT);
#else
        localtime_r(&TimeT, &TM);
#endif

        int Hour = TM.tm_hour;
        int DayOfWeek = TM.tm_wday; // 0 = Sunday

        // 检查周末
        if (!Config.Schedule.bRunOnWeekends && (DayOfWeek == 0 || DayOfWeek == 6))
        {
            LNT_LOG_DEBUG("周末跳过抓取");
            return;
        }

        // 检查工作时间
        if (Hour < Config.Schedule.StartHour || Hour >= Config.Schedule.EndHour)
        {
            LNT_LOG_DEBUG("非工作时间跳过抓取 (当前: {}点, 工作时间: {}-{}点)",
                          Hour, Config.Schedule.StartHour, Config.Schedule.EndHour);
            return;
        }

        // 执行抓取
        CrawlAllNow();
    }

    void FCrawlerManager::ResetStats()
    {
        Stats = FCrawlerStats();
        LNT_LOG_INFO("统计信息已重置");
    }

    FString FCrawlerManager::ExportStatsReport() const
    {
        std::ostringstream SS;

        SS << "========================================\n";
        SS << "  爬虫运行统计报告\n";
        SS << "========================================\n\n";

        SS << "请求统计:\n";
        SS << "  总请求数: " << Stats.TotalRequests << "\n";
        SS << "  成功请求: " << Stats.SuccessRequests << "\n";
        SS << "  失败请求: " << Stats.FailedRequests << "\n";
        SS << "  成功率: " << std::fixed << std::setprecision(1)
                << (Stats.GetSuccessRate() * 100) << "%\n\n";

        SS << "数据统计:\n";
        SS << "  总抓取新闻: " << Stats.TotalNewsCount << "\n";
        SS << "  有效新闻: " << Stats.ValidNewsCount << "\n";
        SS << "  重复新闻: " << Stats.DuplicateCount << "\n\n";

        SS << "性能统计:\n";
        SS << "  平均响应时间: " << std::fixed << std::setprecision(2)
                << Stats.AvgResponseTimeMs << " ms\n";
        SS << "  当前 QPS: " << std::fixed << std::setprecision(2)
                << Stats.CurrentQPS << "\n";
        SS << "  运行时间: " << Stats.RunningTimeSec << " 秒\n\n";

        SS << "平台统计:\n";
        for (const auto &Pair: Stats.PlatformSuccessRates)
        {
            SS << "  平台 " << static_cast<int>(Pair.first) << ": "
                    << std::fixed << std::setprecision(1) << (Pair.second * 100) << "% 成功率\n";
        }

        SS << "\n========================================\n";

        return SS.str();
    }

    bool FCrawlerManager::ReloadConfig(const FString &ConfigPath)
    {
        auto NewConfig = FCrawlerConfig::LoadFromFile(ConfigPath);

        if (!NewConfig.has_value())
        {
            LNT_LOG_ERROR("无法加载配置文件: {}", ConfigPath);
            return false;
        }

        if (!NewConfig->Validate())
        {
            LNT_LOG_ERROR("配置验证失败");
            return false;
        }

        // 热更新配置
        Config = NewConfig.value();

        LNT_LOG_INFO("配置已热更新: {}", ConfigPath);

        return true;
    }
} // namespace LetNewsTool