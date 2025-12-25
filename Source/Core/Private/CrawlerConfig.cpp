// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Core/Public/CrawlerConfig.h"
#include <fstream>
#include <sstream>
#include <filesystem>

namespace LetNewsTool
{
    // ============================================================================
    // 简易 JSON 解析辅助
    // ============================================================================
    namespace JsonHelper
    {
        /**
         * 跳过空白字符
         */
        void SkipWhitespace(const FString &Json, size_t &Pos)
        {
            while (Pos < Json.size() && std::isspace(Json[Pos]))
            {
                ++Pos;
            }
        }

        /**
         * 解析字符串值
         */
        FString ParseString(const FString &Json, size_t &Pos)
        {
            SkipWhitespace(Json, Pos);

            if (Pos >= Json.size() || Json[Pos] != '"')
            {
                return "";
            }

            ++Pos; // 跳过开始引号
            FString Result;

            while (Pos < Json.size() && Json[Pos] != '"')
            {
                if (Json[Pos] == '\\' && Pos + 1 < Json.size())
                {
                    ++Pos;
                    switch (Json[Pos])
                    {
                        case '"': Result += '"';
                            break;
                        case '\\': Result += '\\';
                            break;
                        case 'n': Result += '\n';
                            break;
                        case 'r': Result += '\r';
                            break;
                        case 't': Result += '\t';
                            break;
                        default: Result += Json[Pos];
                            break;
                    }
                } else
                {
                    Result += Json[Pos];
                }
                ++Pos;
            }

            if (Pos < Json.size())
            {
                ++Pos; // 跳过结束引号
            }

            return Result;
        }

        /**
         * 解析整数值
         */
        int64 ParseInt(const FString &Json, size_t &Pos)
        {
            SkipWhitespace(Json, Pos);

            FString NumStr;
            while (Pos < Json.size() && (std::isdigit(Json[Pos]) || Json[Pos] == '-'))
            {
                NumStr += Json[Pos++];
            }

            return NumStr.empty() ? 0 : std::stoll(NumStr);
        }

        /**
         * 解析浮点数值
         */
        double ParseDouble(const FString &Json, size_t &Pos)
        {
            SkipWhitespace(Json, Pos);

            FString NumStr;
            while (Pos < Json.size() && (std::isdigit(Json[Pos]) || Json[Pos] == '-' || Json[Pos] == '.'))
            {
                NumStr += Json[Pos++];
            }

            return NumStr.empty() ? 0.0 : std::stod(NumStr);
        }

        /**
         * 解析布尔值
         */
        bool ParseBool(const FString &Json, size_t &Pos)
        {
            SkipWhitespace(Json, Pos);

            if (Json.substr(Pos, 4) == "true")
            {
                Pos += 4;
                return true;
            } else if (Json.substr(Pos, 5) == "false")
            {
                Pos += 5;
                return false;
            }

            return false;
        }

        /**
         * 查找键值
         */
        size_t FindKey(const FString &Json, const FString &Key)
        {
            FString SearchKey = "\"" + Key + "\"";
            size_t Pos = Json.find(SearchKey);

            if (Pos != FString::npos)
            {
                Pos += SearchKey.length();
                // 跳过冒号和空白
                while (Pos < Json.size() && (Json[Pos] == ':' || std::isspace(Json[Pos])))
                {
                    ++Pos;
                }
            }

            return Pos;
        }

        /**
         * 获取字符串值
         */
        FString GetString(const FString &Json, const FString &Key, const FString &Default = "")
        {
            size_t Pos = FindKey(Json, Key);
            if (Pos != FString::npos && Pos < Json.size())
            {
                return ParseString(Json, Pos);
            }
            return Default;
        }

        /**
         * 获取整数值
         */
        int64 GetInt(const FString &Json, const FString &Key, int64 Default = 0)
        {
            size_t Pos = FindKey(Json, Key);
            if (Pos != FString::npos && Pos < Json.size())
            {
                return ParseInt(Json, Pos);
            }
            return Default;
        }

        /**
         * 获取浮点值
         */
        double GetDouble(const FString &Json, const FString &Key, double Default = 0.0)
        {
            size_t Pos = FindKey(Json, Key);
            if (Pos != FString::npos && Pos < Json.size())
            {
                return ParseDouble(Json, Pos);
            }
            return Default;
        }

        /**
         * 获取布尔值
         */
        bool GetBool(const FString &Json, const FString &Key, bool Default = false)
        {
            size_t Pos = FindKey(Json, Key);
            if (Pos != FString::npos && Pos < Json.size())
            {
                return ParseBool(Json, Pos);
            }
            return Default;
        }

        /**
         * 获取对象子串
         */
        FString GetObject(const FString &Json, const FString &Key)
        {
            size_t Pos = FindKey(Json, Key);
            if (Pos == FString::npos || Pos >= Json.size() || Json[Pos] != '{')
            {
                return "{}";
            }

            int Depth = 0;
            size_t Start = Pos;

            while (Pos < Json.size())
            {
                if (Json[Pos] == '{') Depth++;
                else if (Json[Pos] == '}') Depth--;

                if (Depth == 0)
                {
                    return Json.substr(Start, Pos - Start + 1);
                }
                ++Pos;
            }

            return "{}";
        }
    } // namespace JsonHelper

    // ============================================================================
    // FCrawlerConfig 实现
    // ============================================================================

    TOptional<FCrawlerConfig> FCrawlerConfig::LoadFromFile(const FString &FilePath)
    {
        // 检查文件是否存在
        if (!std::filesystem::exists(FilePath))
        {
            return std::nullopt;
        }

        // 读取文件内容
        std::ifstream File(FilePath);
        if (!File.is_open())
        {
            return std::nullopt;
        }

        std::stringstream Buffer;
        Buffer << File.rdbuf();
        FString JsonContent = Buffer.str();
        File.close();

        if (JsonContent.empty())
        {
            return std::nullopt;
        }

        // 解析配置
        FCrawlerConfig Config;

        // 基础配置
        Config.Name = JsonHelper::GetString(JsonContent, "name", "HotNewsCrawler");
        Config.Version = JsonHelper::GetString(JsonContent, "version", "1.0.0");
        Config.MaxConcurrency = static_cast<int32>(JsonHelper::GetInt(JsonContent, "maxConcurrency", 10));
        Config.RequestTimeoutSec = static_cast<int32>(JsonHelper::GetInt(JsonContent, "requestTimeoutSec", 30));
        Config.ConnectTimeoutSec = static_cast<int32>(JsonHelper::GetInt(JsonContent, "connectTimeoutSec", 10));
        Config.bRespectRobotsTxt = JsonHelper::GetBool(JsonContent, "respectRobotsTxt", true);

        // 代理配置
        FString ProxyJson = JsonHelper::GetObject(JsonContent, "proxy");
        Config.Proxy.bEnabled = JsonHelper::GetBool(ProxyJson, "enabled", false);
        Config.Proxy.Host = JsonHelper::GetString(ProxyJson, "host", "");
        Config.Proxy.Port = static_cast<int32>(JsonHelper::GetInt(ProxyJson, "port", 0));
        Config.Proxy.Type = JsonHelper::GetString(ProxyJson, "type", "HTTP");
        Config.Proxy.Username = JsonHelper::GetString(ProxyJson, "username", "");
        Config.Proxy.Password = JsonHelper::GetString(ProxyJson, "password", "");

        // 重试配置
        FString RetryJson = JsonHelper::GetObject(JsonContent, "retry");
        Config.Retry.MaxRetries = static_cast<int32>(JsonHelper::GetInt(RetryJson, "maxRetries", 3));
        Config.Retry.RetryIntervalMs = static_cast<int32>(JsonHelper::GetInt(RetryJson, "retryIntervalMs", 1000));
        Config.Retry.bExponentialBackoff = JsonHelper::GetBool(RetryJson, "exponentialBackoff", true);
        Config.Retry.BackoffMultiplier = static_cast<float>(JsonHelper::GetDouble(RetryJson, "backoffMultiplier", 2.0));

        // 频率限制配置
        FString RateLimitJson = JsonHelper::GetObject(JsonContent, "rateLimit");
        Config.RateLimit.MaxQPS = static_cast<int32>(JsonHelper::GetInt(RateLimitJson, "maxQPS", 50));
        Config.RateLimit.MinIntervalMs = static_cast<int32>(JsonHelper::GetInt(RateLimitJson, "minIntervalMs", 100));
        Config.RateLimit.MaxIntervalMs = static_cast<int32>(JsonHelper::GetInt(RateLimitJson, "maxIntervalMs", 500));
        Config.RateLimit.bRandomDelay = JsonHelper::GetBool(RateLimitJson, "randomDelay", true);

        // 调度配置
        FString ScheduleJson = JsonHelper::GetObject(JsonContent, "schedule");
        Config.Schedule.bEnableSchedule = JsonHelper::GetBool(ScheduleJson, "enabled", true);
        Config.Schedule.IntervalMinutes = static_cast<int32>(JsonHelper::GetInt(ScheduleJson, "intervalMinutes", 5));
        Config.Schedule.StartHour = static_cast<int32>(JsonHelper::GetInt(ScheduleJson, "startHour", 8));
        Config.Schedule.EndHour = static_cast<int32>(JsonHelper::GetInt(ScheduleJson, "endHour", 22));
        Config.Schedule.bRunOnWeekends = JsonHelper::GetBool(ScheduleJson, "runOnWeekends", true);

        // 存储配置
        FString StorageJson = JsonHelper::GetObject(JsonContent, "storage");
        FString StorageTypeStr = JsonHelper::GetString(StorageJson, "type", "JSON");
        if (StorageTypeStr == "JSON") Config.StorageType = EStorageType::JSON;
        else if (StorageTypeStr == "CSV") Config.StorageType = EStorageType::CSV;
        else if (StorageTypeStr == "XML") Config.StorageType = EStorageType::XML;
        else if (StorageTypeStr == "MySQL") Config.StorageType = EStorageType::MySQL;

        Config.StoragePath = JsonHelper::GetString(StorageJson, "path", "Data/Export");

        // 日志配置
        FString LogJson = JsonHelper::GetObject(JsonContent, "log");
        FString LogLevelStr = JsonHelper::GetString(LogJson, "level", "Info");
        if (LogLevelStr == "Debug") Config.LogLevel = ELogLevel::Debug;
        else if (LogLevelStr == "Info") Config.LogLevel = ELogLevel::Info;
        else if (LogLevelStr == "Warning") Config.LogLevel = ELogLevel::Warning;
        else if (LogLevelStr == "Error") Config.LogLevel = ELogLevel::Error;

        Config.LogPath = JsonHelper::GetString(LogJson, "path", "Data/Logs");

        // 功能开关
        FString FeaturesJson = JsonHelper::GetObject(JsonContent, "features");
        Config.bEnableDeduplication = JsonHelper::GetBool(FeaturesJson, "enableDeduplication", true);
        Config.bEnableContentCleaning = JsonHelper::GetBool(FeaturesJson, "enableContentCleaning", true);
        Config.bEnableHotReload = JsonHelper::GetBool(FeaturesJson, "enableHotReload", true);
        Config.bEnableMonitoring = JsonHelper::GetBool(FeaturesJson, "enableMonitoring", true);
        Config.AlertThreshold = static_cast<float>(JsonHelper::GetDouble(FeaturesJson, "alertThreshold", 0.8));

        return Config;
    }

    bool FCrawlerConfig::SaveToFile(const FString &FilePath) const
    {
        // 确保目录存在
        std::filesystem::path Path(FilePath);
        if (Path.has_parent_path())
        {
            std::filesystem::create_directories(Path.parent_path());
        }

        std::ofstream File(FilePath);
        if (!File.is_open())
        {
            return false;
        }

        // 生成JSON
        File << "{\n";
        File << "  \"name\": \"" << Name << "\",\n";
        File << "  \"version\": \"" << Version << "\",\n";
        File << "  \"maxConcurrency\": " << MaxConcurrency << ",\n";
        File << "  \"requestTimeoutSec\": " << RequestTimeoutSec << ",\n";
        File << "  \"connectTimeoutSec\": " << ConnectTimeoutSec << ",\n";
        File << "  \"respectRobotsTxt\": " << (bRespectRobotsTxt ? "true" : "false") << ",\n";

        // 代理配置
        File << "  \"proxy\": {\n";
        File << "    \"enabled\": " << (Proxy.bEnabled ? "true" : "false") << ",\n";
        File << "    \"host\": \"" << Proxy.Host << "\",\n";
        File << "    \"port\": " << Proxy.Port << ",\n";
        File << "    \"type\": \"" << Proxy.Type << "\"\n";
        File << "  },\n";

        // 重试配置
        File << "  \"retry\": {\n";
        File << "    \"maxRetries\": " << Retry.MaxRetries << ",\n";
        File << "    \"retryIntervalMs\": " << Retry.RetryIntervalMs << ",\n";
        File << "    \"exponentialBackoff\": " << (Retry.bExponentialBackoff ? "true" : "false") << "\n";
        File << "  },\n";

        // 频率限制配置
        File << "  \"rateLimit\": {\n";
        File << "    \"maxQPS\": " << RateLimit.MaxQPS << ",\n";
        File << "    \"minIntervalMs\": " << RateLimit.MinIntervalMs << ",\n";
        File << "    \"maxIntervalMs\": " << RateLimit.MaxIntervalMs << ",\n";
        File << "    \"randomDelay\": " << (RateLimit.bRandomDelay ? "true" : "false") << "\n";
        File << "  },\n";

        // 调度配置
        File << "  \"schedule\": {\n";
        File << "    \"enabled\": " << (Schedule.bEnableSchedule ? "true" : "false") << ",\n";
        File << "    \"intervalMinutes\": " << Schedule.IntervalMinutes << ",\n";
        File << "    \"startHour\": " << Schedule.StartHour << ",\n";
        File << "    \"endHour\": " << Schedule.EndHour << "\n";
        File << "  },\n";

        // 存储配置
        File << "  \"storage\": {\n";
        File << "    \"type\": \"";
        switch (StorageType)
        {
            case EStorageType::JSON: File << "JSON";
                break;
            case EStorageType::CSV: File << "CSV";
                break;
            case EStorageType::XML: File << "XML";
                break;
            case EStorageType::MySQL: File << "MySQL";
                break;
            default: File << "JSON";
                break;
        }
        File << "\",\n";
        File << "    \"path\": \"" << StoragePath << "\"\n";
        File << "  },\n";

        // 日志配置
        File << "  \"log\": {\n";
        File << "    \"level\": \"";
        switch (LogLevel)
        {
            case ELogLevel::Debug: File << "Debug";
                break;
            case ELogLevel::Info: File << "Info";
                break;
            case ELogLevel::Warning: File << "Warning";
                break;
            case ELogLevel::Error: File << "Error";
                break;
            default: File << "Info";
                break;
        }
        File << "\",\n";
        File << "    \"path\": \"" << LogPath << "\"\n";
        File << "  },\n";

        // 功能开关
        File << "  \"features\": {\n";
        File << "    \"enableDeduplication\": " << (bEnableDeduplication ? "true" : "false") << ",\n";
        File << "    \"enableContentCleaning\": " << (bEnableContentCleaning ? "true" : "false") << ",\n";
        File << "    \"enableHotReload\": " << (bEnableHotReload ? "true" : "false") << ",\n";
        File << "    \"enableMonitoring\": " << (bEnableMonitoring ? "true" : "false") << ",\n";
        File << "    \"alertThreshold\": " << AlertThreshold << "\n";
        File << "  }\n";

        File << "}\n";

        File.close();
        return true;
    }

    bool FCrawlerConfig::Validate() const
    {
        // 验证基础配置
        if (MaxConcurrency <= 0 || MaxConcurrency > 100)
        {
            return false;
        }

        if (RequestTimeoutSec <= 0 || RequestTimeoutSec > 300)
        {
            return false;
        }

        // 验证频率限制
        if (RateLimit.MaxQPS <= 0 || RateLimit.MaxQPS > 1000)
        {
            return false;
        }

        // 验证调度配置
        if (Schedule.StartHour < 0 || Schedule.StartHour > 23)
        {
            return false;
        }

        if (Schedule.EndHour < 0 || Schedule.EndHour > 23)
        {
            return false;
        }

        // 验证告警阈值
        if (AlertThreshold < 0.0f || AlertThreshold > 1.0f)
        {
            return false;
        }

        return true;
    }

    FCrawlerConfig FCrawlerConfig::GetDefault()
    {
        FCrawlerConfig Config;

        // 基础配置
        Config.Name = "HotNewsCrawler";
        Config.Version = "1.0.0";
        Config.MaxConcurrency = 10;
        Config.RequestTimeoutSec = 30;
        Config.ConnectTimeoutSec = 10;
        Config.bRespectRobotsTxt = true;

        // 默认 User-Agent 列表
        Config.UserAgents = {
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/119.0.0.0 Safari/537.36",
            "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36"
        };

        // 默认请求头
        Config.DefaultHeaders = {
            {"Accept", "text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8"},
            {"Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8"},
            {"Accept-Encoding", "gzip, deflate"},
            {"Connection", "keep-alive"}
        };

        // 重试配置
        Config.Retry.MaxRetries = 3;
        Config.Retry.RetryIntervalMs = 1000;
        Config.Retry.bExponentialBackoff = true;
        Config.Retry.BackoffMultiplier = 2.0f;

        // 频率限制
        Config.RateLimit.MaxQPS = 50;
        Config.RateLimit.MinIntervalMs = 100;
        Config.RateLimit.MaxIntervalMs = 500;
        Config.RateLimit.bRandomDelay = true;

        // 调度配置
        Config.Schedule.bEnableSchedule = true;
        Config.Schedule.IntervalMinutes = 5;
        Config.Schedule.StartHour = 8;
        Config.Schedule.EndHour = 22;
        Config.Schedule.bRunOnWeekends = true;

        // 存储配置
        Config.StorageType = EStorageType::JSON;
        Config.StoragePath = "Data/Export";
        Config.LogPath = "Data/Logs";
        Config.CachePath = "Data/Cache";
        Config.LogLevel = ELogLevel::Info;

        // 功能开关
        Config.bEnableDeduplication = true;
        Config.bEnableContentCleaning = true;
        Config.bEnableHotReload = true;
        Config.bEnableMonitoring = true;
        Config.AlertThreshold = 0.8f;

        return Config;
    }
} // namespace LetNewsTool
