// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

/**
 * 核心类型定义
 * 遵循 UnrealEngine 代码规范
 */

#include <cstdint>
#include <string>
#include <memory>
#include <vector>
#include <functional>
#include <chrono>
#include <optional>

namespace LetNewsTool
{
    // ============================================================================
    // 基础类型别名
    // ============================================================================

    using int8 = std::int8_t;
    using int16 = std::int16_t;
    using int32 = std::int32_t;
    using int64 = std::int64_t;

    using uint8 = std::uint8_t;
    using uint16 = std::uint16_t;
    using uint32 = std::uint32_t;
    using uint64 = std::uint64_t;

    using FString = std::string;
    using FWideString = std::wstring;

    template<typename T>
    using TSharedPtr = std::shared_ptr<T>;

    template<typename T>
    using TUniquePtr = std::unique_ptr<T>;

    template<typename T>
    using TWeakPtr = std::weak_ptr<T>;

    template<typename T>
    using TArray = std::vector<T>;

    template<typename T>
    using TOptional = std::optional<T>;

    template<typename T>
    using TFunction = std::function<T>;

    // ============================================================================
    // 时间类型
    // ============================================================================

    using FDateTime = std::chrono::system_clock::time_point;
    using FTimespan = std::chrono::milliseconds;

    // ============================================================================
    // 枚举类型
    // ============================================================================

    /** 日志级别 */
    enum class ELogLevel : uint8
    {
        Debug = 0,
        Info = 1,
        Warning = 2,
        Error = 3,
        Fatal = 4
    };

    /** 爬虫运行状态 */
    enum class ECrawlerStatus : uint8
    {
        Idle = 0, // 空闲
        Running = 1, // 运行中
        Paused = 2, // 暂停
        Stopping = 3, // 停止中
        Error = 4 // 错误
    };

    /** 平台类型 */
    enum class EPlatformType : uint8
    {
        Unknown = 0,
        Sina = 1, // 新浪新闻
        Tencent = 2, // 腾讯新闻
        NetEase = 3, // 网易新闻
        Toutiao = 4, // 今日头条
        ThePaper = 5 // 澎湃新闻
    };

    /** 存储类型 */
    enum class EStorageType : uint8
    {
        JSON = 0,
        CSV = 1,
        XML = 2,
        MySQL = 3,
        PostgreSQL = 4,
        Redis = 5,
        MongoDB = 6
    };

    /** HTTP请求方法 */
    enum class EHttpMethod : uint8
    {
        Get = 0,
        Post = 1,
        Put = 2,
        Delete = 3
    };

    /** 数据状态 */
    enum class EDataStatus : uint8
    {
        Valid = 0, // 有效
        Invalid = 1, // 无效
        Duplicate = 2, // 重复
        Incomplete = 3 // 不完整
    };

    // ============================================================================
    // 宏定义
    // ============================================================================

#define LNT_API
#define LNT_INLINE inline
#define LNT_FORCEINLINE __forceinline

#define DECLARE_DELEGATE(DelegateName) \
    using DelegateName = TFunction<void()>

#define DECLARE_DELEGATE_OneParam(DelegateName, Param1Type) \
    using DelegateName = TFunction<void(Param1Type)>

#define DECLARE_DELEGATE_TwoParams(DelegateName, Param1Type, Param2Type) \
    using DelegateName = TFunction<void(Param1Type, Param2Type)>

    // ============================================================================
    // 前向声明
    // ============================================================================

    struct FNewsItem;
    struct FCrawlerConfig;
    struct FPlatformConfig;
    struct FHttpRequest;
    struct FHttpResponse;

    class FCrawlerManager;
    class FTaskScheduler;
    class FNetworkManager;
    class FStorageManager;
    class FLogManager;

    class IPlatformAdapter;
    class IStorageProvider;
    class IParser;
} // namespace LetNewsTool
