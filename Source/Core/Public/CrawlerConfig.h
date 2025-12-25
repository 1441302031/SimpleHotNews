// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "CoreTypes.h"

namespace LetNewsTool
{
    /**
 * FProxyConfig - 代理配置
 */
    struct LNT_API FProxyConfig
    {
        /** 代理地址 */
        FString Host;

        /** 代理端口 */
        int32 Port = 0;

        /** 代理类型（HTTP/SOCKS5） */
        FString Type = "HTTP";

        /** 用户名（可选） */
        FString Username;

        /** 密码（可选） */
        FString Password;

        /** 是否启用 */
        bool bEnabled = false;
    };

    /**
 * FRetryConfig - 重试配置
 */
    struct LNT_API FRetryConfig
    {
        /** 最大重试次数 */
        int32 MaxRetries = 3;

        /** 重试间隔（毫秒） */
        int32 RetryIntervalMs = 1000;

        /** 是否启用指数退避 */
        bool bExponentialBackoff = true;

        /** 退避乘数 */
        float BackoffMultiplier = 2.0f;
    };

    /**
 * FRateLimitConfig - 频率限制配置
 */
    struct LNT_API FRateLimitConfig
    {
        /** 每秒最大请求数（QPS） */
        int32 MaxQPS = 50;

        /** 请求最小间隔（毫秒） */
        int32 MinIntervalMs = 100;

        /** 请求最大间隔（毫秒） */
        int32 MaxIntervalMs = 500;

        /** 是否启用随机延迟 */
        bool bRandomDelay = true;
    };

    /**
 * FScheduleConfig - 调度配置
 */
    struct LNT_API FScheduleConfig
    {
        /** 抓取间隔（分钟） */
        int32 IntervalMinutes = 5;

        /** 是否启用定时抓取 */
        bool bEnableSchedule = true;

        /** 开始时间（小时，24小时制） */
        int32 StartHour = 8;

        /** 结束时间（小时，24小时制） */
        int32 EndHour = 22;

        /** 是否在周末运行 */
        bool bRunOnWeekends = true;
    };

    /**
 * FCrawlerConfig - 爬虫主配置
 */
    struct LNT_API FCrawlerConfig
    {
    public:
        // ========================================================================
        // 基础配置
        // ========================================================================

        /** 爬虫名称 */
        FString Name = "HotNewsCrawler";

        /** 版本号 */
        FString Version = "1.0.0";

        /** 最大并发数 */
        int32 MaxConcurrency = 10;

        /** 请求超时时间（秒） */
        int32 RequestTimeoutSec = 30;

        /** 连接超时时间（秒） */
        int32 ConnectTimeoutSec = 10;

        // ========================================================================
        // 请求头配置
        // ========================================================================

        /** User-Agent列表（随机选择） */
        TArray<FString> UserAgents;

        /** 默认请求头 */
        TArray<std::pair<FString, FString> > DefaultHeaders;

        /** 是否遵守robots.txt */
        bool bRespectRobotsTxt = true;

        // ========================================================================
        // 子配置
        // ========================================================================

        /** 代理配置 */
        FProxyConfig Proxy;

        /** 重试配置 */
        FRetryConfig Retry;

        /** 频率限制配置 */
        FRateLimitConfig RateLimit;

        /** 调度配置 */
        FScheduleConfig Schedule;

        // ========================================================================
        // 存储配置
        // ========================================================================

        /** 存储类型 */
        EStorageType StorageType = EStorageType::JSON;

        /** 存储路径 */
        FString StoragePath = "Data/Export";

        /** 日志路径 */
        FString LogPath = "Data/Logs";

        /** 缓存路径 */
        FString CachePath = "Data/Cache";

        /** 日志级别 */
        ELogLevel LogLevel = ELogLevel::Info;

        // ========================================================================
        // 功能开关
        // ========================================================================

        /** 是否启用去重 */
        bool bEnableDeduplication = true;

        /** 是否启用内容清洗 */
        bool bEnableContentCleaning = true;

        /** 是否启用热更新配置 */
        bool bEnableHotReload = true;

        /** 是否启用监控告警 */
        bool bEnableMonitoring = true;

        /** 告警阈值（成功率低于此值触发告警） */
        float AlertThreshold = 0.8f;

    public:
        /** 从JSON文件加载配置 */
        static TOptional<FCrawlerConfig> LoadFromFile(const FString &FilePath);

        /** 保存配置到JSON文件 */
        bool SaveToFile(const FString &FilePath) const;

        /** 验证配置有效性 */
        bool Validate() const;

        /** 获取默认配置 */
        static FCrawlerConfig GetDefault();
    };
} // namespace LetNewsTool