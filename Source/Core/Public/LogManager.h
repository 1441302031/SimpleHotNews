// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include <sstream>

namespace LetNewsTool
{
    /**
 * FLogConfig - 日志配置
 */
    struct LNT_API FLogConfig
    {
        /** 日志级别 */
        ELogLevel Level = ELogLevel::Info;

        /** 日志路径 */
        FString LogPath = "Data/Logs";

        /** 日志文件名前缀 */
        FString FilePrefix = "crawler";

        /** 是否输出到控制台 */
        bool bLogToConsole = true;

        /** 是否输出到文件 */
        bool bLogToFile = true;

        /** 单文件最大大小（MB） */
        int32 MaxFileSizeMB = 50;

        /** 最大保留文件数 */
        int32 MaxFiles = 10;

        /** 是否启用异步写入 */
        bool bAsyncWrite = true;

        /** 日志格式 */
        FString Format = "[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v";
    };

    /**
 * FLogManager - 日志管理器
 * 基于spdlog封装的日志系统
 */
    class LNT_API FLogManager
    {
    public:
        /** 单例获取 */
        static FLogManager &Get();

        /** 初始化 */
        bool Initialize(const FLogConfig &Config);

        /** 关闭 */
        void Shutdown();

        /** 是否已初始化 */
        bool IsInitialized() const { return bInitialized; }

        // ========================================================================
        // 日志输出
        // ========================================================================

        /** 调试日志 */
        template<typename... Args>
        void Debug(const char *Format, Args &&... args)
        {
            Log(ELogLevel::Debug, Format, std::forward<Args>(args)...);
        }

        /** 信息日志 */
        template<typename... Args>
        void Info(const char *Format, Args &&... args)
        {
            Log(ELogLevel::Info, Format, std::forward<Args>(args)...);
        }

        /** 警告日志 */
        template<typename... Args>
        void Warning(const char *Format, Args &&... args)
        {
            Log(ELogLevel::Warning, Format, std::forward<Args>(args)...);
        }

        /** 错误日志 */
        template<typename... Args>
        void Error(const char *Format, Args &&... args)
        {
            Log(ELogLevel::Error, Format, std::forward<Args>(args)...);
        }

        /** 致命错误日志 */
        template<typename... Args>
        void Fatal(const char *Format, Args &&... args)
        {
            Log(ELogLevel::Fatal, Format, std::forward<Args>(args)...);
        }

        /** 通用日志 */
        template<typename... Args>
        void Log(ELogLevel Level, const char *Format, Args &&... args)
        {
            if (Level < CurrentLevel) return;

            // 使用spdlog格式化并输出
            LogImpl(Level, FormatMessage(Format, std::forward<Args>(args)...));
        }

        // ========================================================================
        // 配置
        // ========================================================================

        /** 设置日志级别 */
        void SetLevel(ELogLevel Level) { CurrentLevel = Level; }

        /** 获取日志级别 */
        ELogLevel GetLevel() const { return CurrentLevel; }

        /** 刷新日志缓冲区 */
        void Flush();

    private:
        FLogManager() = default;

        ~FLogManager() = default;

        FLogManager(const FLogManager &) = delete;

        FLogManager &operator=(const FLogManager &) = delete;

        /** 日志实现 */
        void LogImpl(ELogLevel Level, const FString &Message);

        /** 格式化消息 */
        template<typename... Args>
        FString FormatMessage(const char *Format, Args &&... args)
        {
            // 简单的格式化实现
            std::ostringstream oss;
            FormatHelper(oss, Format, std::forward<Args>(args)...);
            return oss.str();
        }

        void FormatHelper(std::ostringstream &oss, const char *format)
        {
            oss << format;
        }

        template<typename T, typename... Args>
        void FormatHelper(std::ostringstream &oss, const char *format, T &&value, Args &&... args)
        {
            while (*format)
            {
                if (*format == '{' && *(format + 1) == '}')
                {
                    oss << std::forward<T>(value);
                    FormatHelper(oss, format + 2, std::forward<Args>(args)...);
                    return;
                }
                oss << *format++;
            }
        }

        /** 获取日志级别字符串 */
        const char *GetLevelString(ELogLevel Level) const;

    private:
        FLogConfig Config;
        ELogLevel CurrentLevel = ELogLevel::Info;
        bool bInitialized = false;

        class FImpl;
        TUniquePtr<FImpl> Impl;
    };

    // ============================================================================
    // 日志宏定义
    // ============================================================================

#define LNT_LOG_DEBUG(Format, ...) \
    LetNewsTool::FLogManager::Get().Debug(Format, ##__VA_ARGS__)

#define LNT_LOG_INFO(Format, ...) \
    LetNewsTool::FLogManager::Get().Info(Format, ##__VA_ARGS__)

#define LNT_LOG_WARNING(Format, ...) \
    LetNewsTool::FLogManager::Get().Warning(Format, ##__VA_ARGS__)

#define LNT_LOG_ERROR(Format, ...) \
    LetNewsTool::FLogManager::Get().Error(Format, ##__VA_ARGS__)

#define LNT_LOG_FATAL(Format, ...) \
    LetNewsTool::FLogManager::Get().Fatal(Format, ##__VA_ARGS__)

#define LNT_LOG(Level, Format, ...) \
    LetNewsTool::FLogManager::Get().Log(Level, Format, ##__VA_ARGS__)
} // namespace LetNewsTool