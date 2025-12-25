// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"
#include "Core/Public/NewsItem.h"
#include "Core/Public/CrawlerConfig.h"
#include "Platform/Public/IPlatformAdapter.h"

namespace LetNewsTool
{
    /**
 * FCrawlerTask - 抓取任务
 */
    struct LNT_API FCrawlerTask
    {
        /** 任务ID */
        uint64 TaskId = 0;

        /** 目标平台 */
        EPlatformType Platform = EPlatformType::Unknown;

        /** 任务URL */
        FString Url;

        /** 任务类型（热点列表/详情页） */
        FString TaskType = "HotList";

        /** 创建时间 */
        int64 CreateTime = 0;

        /** 开始时间 */
        int64 StartTime = 0;

        /** 完成时间 */
        int64 CompleteTime = 0;

        /** 重试次数 */
        int32 RetryCount = 0;

        /** 任务状态 */
        ECrawlerStatus Status = ECrawlerStatus::Idle;

        /** 优先级（数值越大优先级越高） */
        int32 Priority = 0;
    };

    /**
 * FCrawlerStats - 爬虫统计信息
 */
    struct LNT_API FCrawlerStats
    {
        /** 总请求数 */
        int64 TotalRequests = 0;

        /** 成功请求数 */
        int64 SuccessRequests = 0;

        /** 失败请求数 */
        int64 FailedRequests = 0;

        /** 总抓取新闻数 */
        int64 TotalNewsCount = 0;

        /** 有效新闻数 */
        int64 ValidNewsCount = 0;

        /** 重复新闻数 */
        int64 DuplicateCount = 0;

        /** 平均响应时间（毫秒） */
        double AvgResponseTimeMs = 0.0;

        /** 运行时间（秒） */
        int64 RunningTimeSec = 0;

        /** 当前QPS */
        double CurrentQPS = 0.0;

        /** 各平台成功率 */
        TArray<std::pair<EPlatformType, float> > PlatformSuccessRates;

        /** 获取总体成功率 */
        float GetSuccessRate() const
        {
            if (TotalRequests == 0) return 1.0f;
            return static_cast<float>(SuccessRequests) / TotalRequests;
        }
    };

    /** 抓取完成回调 */
    DECLARE_DELEGATE_OneParam(FOnCrawlComplete, const FNewsItemList &);

    /** 状态变更回调 */
    DECLARE_DELEGATE_OneParam(FOnStatusChanged, ECrawlerStatus);

    /** 告警回调 */
    DECLARE_DELEGATE_TwoParams(FOnAlert, const FString & /* AlertType */, const FString & /* Message */);

    /**
 * FCrawlerManager - 爬虫管理器
 * 负责协调所有抓取任务
 */
    class LNT_API FCrawlerManager
    {
    public:
        /** 单例获取 */
        static FCrawlerManager &Get();

        /** 初始化 */
        bool Initialize(const FCrawlerConfig &Config);

        /** 关闭 */
        void Shutdown();

        /** 是否已初始化 */
        bool IsInitialized() const { return bInitialized; }

        // ========================================================================
        // 平台管理
        // ========================================================================

        /**
     * 注册平台适配器
     * @param Adapter 平台适配器
     */
        void RegisterPlatform(TSharedPtr<IPlatformAdapter> Adapter);

        /**
     * 注销平台适配器
     * @param Type 平台类型
     */
        void UnregisterPlatform(EPlatformType Type);

        /**
     * 获取平台适配器
     * @param Type 平台类型
     * @return 平台适配器
     */
        TSharedPtr<IPlatformAdapter> GetPlatformAdapter(EPlatformType Type) const;

        /**
     * 获取所有已注册平台
     */
        TArray<EPlatformType> GetRegisteredPlatforms() const;

        // ========================================================================
        // 抓取控制
        // ========================================================================

        /** 开始抓取（所有平台） */
        void Start();

        /** 停止抓取 */
        void Stop();

        /** 暂停抓取 */
        void Pause();

        /** 恢复抓取 */
        void Resume();

        /**
     * 立即抓取指定平台
     * @param Platform 平台类型
     */
        void CrawlNow(EPlatformType Platform);

        /**
     * 立即抓取所有平台
     */
        void CrawlAllNow();

        /** 获取当前状态 */
        ECrawlerStatus GetStatus() const { return CurrentStatus; }

        // ========================================================================
        // 统计与监控
        // ========================================================================

        /** 获取统计信息 */
        const FCrawlerStats &GetStats() const { return Stats; }

        /** 重置统计 */
        void ResetStats();

        /** 导出统计报告 */
        FString ExportStatsReport() const;

        // ========================================================================
        // 配置管理
        // ========================================================================

        /** 获取配置 */
        const FCrawlerConfig &GetConfig() const { return Config; }

        /** 热更新配置 */
        bool ReloadConfig(const FString &ConfigPath);

        // ========================================================================
        // 回调绑定
        // ========================================================================

        /** 绑定抓取完成回调 */
        void SetOnCrawlComplete(FOnCrawlComplete Callback) { OnCrawlComplete = std::move(Callback); }

        /** 绑定状态变更回调 */
        void SetOnStatusChanged(FOnStatusChanged Callback) { OnStatusChanged = std::move(Callback); }

        /** 绑定告警回调 */
        void SetOnAlert(FOnAlert Callback) { OnAlert = std::move(Callback); }

    private:
        FCrawlerManager() = default;

        ~FCrawlerManager() = default;

        FCrawlerManager(const FCrawlerManager &) = delete;

        FCrawlerManager &operator=(const FCrawlerManager &) = delete;

        /** 主循环 */
        void MainLoop();

        /** 执行抓取任务 */
        void ExecuteTask(const FCrawlerTask &Task);

        /** 处理抓取结果 */
        void ProcessResult(EPlatformType Platform, const FNewsItemList &Result);

        /** 检查告警条件 */
        void CheckAlertConditions();

        /** 调度下次抓取 */
        void ScheduleNextCrawl();

    private:
        /** 爬虫配置 */
        FCrawlerConfig Config;

        /** 当前状态 */
        ECrawlerStatus CurrentStatus = ECrawlerStatus::Idle;

        /** 统计信息 */
        FCrawlerStats Stats;

        /** 平台适配器映射 */
        TArray<std::pair<EPlatformType, TSharedPtr<IPlatformAdapter> > > PlatformAdapters;

        /** 任务队列 */
        TArray<FCrawlerTask> TaskQueue;

        /** 是否已初始化 */
        bool bInitialized = false;

        /** 是否正在运行 */
        bool bIsRunning = false;

        // 回调
        FOnCrawlComplete OnCrawlComplete;
        FOnStatusChanged OnStatusChanged;
        FOnAlert OnAlert;
    };
} // namespace LetNewsTool