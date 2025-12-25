// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"
#include "Core/Public/NewsItem.h"

namespace LetNewsTool
{
    /**
 * FPlatformConfig - 平台配置
 */
    struct LNT_API FPlatformConfig
    {
        /** 平台类型 */
        EPlatformType Type = EPlatformType::Unknown;

        /** 平台名称 */
        FString Name;

        /** 平台显示名称 */
        FString DisplayName;

        /** 热点列表URL */
        FString HotListUrl;

        /** 新闻详情URL模板 */
        FString DetailUrlTemplate;

        /** API密钥（如需要） */
        FString ApiKey;

        /** 是否启用 */
        bool bEnabled = true;

        /** 自定义请求头 */
        TArray<std::pair<FString, FString> > CustomHeaders;

        /** 解析规则配置路径 */
        FString ParserRulesPath;

        /** 响应格式（HTML/JSON/XML） */
        FString ResponseFormat = "HTML";
    };

    /**
 * IPlatformAdapter - 平台适配器接口
 * 每个目标平台需要实现此接口
 */
    class LNT_API IPlatformAdapter
    {
    public:
        /** 虚析构函数 */
        virtual ~IPlatformAdapter() = default;

        // ========================================================================
        // 平台信息
        // ========================================================================

        /** 获取平台类型 */
        virtual EPlatformType GetPlatformType() const = 0;

        /** 获取平台名称 */
        virtual FString GetPlatformName() const = 0;

        /** 获取平台配置 */
        virtual const FPlatformConfig &GetConfig() const = 0;

        // ========================================================================
        // 抓取接口
        // ========================================================================

        /** 
     * 抓取热点列表
     * @return 热点新闻列表
     */
        virtual FNewsItemList FetchHotList() = 0;

        /**
     * 抓取新闻详情
     * @param Url 新闻URL
     * @return 新闻详情
     */
        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) = 0;

        /**
     * 异步抓取热点列表
     * @param Callback 完成回调
     */
        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) = 0;

        // ========================================================================
        // 解析接口
        // ========================================================================

        /**
     * 解析热点列表响应
     * @param ResponseBody 响应内容
     * @return 解析后的新闻列表
     */
        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) = 0;

        /**
     * 解析新闻详情响应
     * @param ResponseBody 响应内容
     * @return 解析后的新闻详情
     */
        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) = 0;

        // ========================================================================
        // 反爬适配
        // ========================================================================

        /** 获取随机User-Agent */
        virtual FString GetRandomUserAgent() const = 0;

        /** 获取请求头 */
        virtual TArray<std::pair<FString, FString> > GetRequestHeaders() const = 0;

        /** 处理验证码（如需要） */
        virtual bool HandleCaptcha(const FString &CaptchaData) { return false; }

        // ========================================================================
        // 状态检查
        // ========================================================================

        /** 检查平台是否可用 */
        virtual bool IsAvailable() const = 0;

        /** 检查是否遵守robots.txt */
        virtual bool CheckRobotsTxt() const = 0;

        /** 获取最后一次错误信息 */
        virtual FString GetLastError() const = 0;
    };

    /**
 * FPlatformAdapterBase - 平台适配器基类
 * 提供通用实现
 */
    class LNT_API FPlatformAdapterBase : public IPlatformAdapter
    {
    protected:
        /** 平台配置 */
        FPlatformConfig Config;

        /** 最后错误信息 */
        FString LastError;

        /** 是否可用 */
        bool bIsAvailable = true;

        /** User-Agent列表 */
        TArray<FString> UserAgentPool;

    public:
        /** 构造函数 */
        explicit FPlatformAdapterBase(const FPlatformConfig &InConfig);

        /** 析构函数 */
        virtual ~FPlatformAdapterBase() = default;

        // ========================================================================
        // IPlatformAdapter 接口实现
        // ========================================================================

        virtual EPlatformType GetPlatformType() const override { return Config.Type; }
        virtual FString GetPlatformName() const override { return Config.Name; }
        virtual const FPlatformConfig &GetConfig() const override { return Config; }

        virtual FString GetRandomUserAgent() const override;

        virtual TArray<std::pair<FString, FString> > GetRequestHeaders() const override;

        virtual bool IsAvailable() const override { return bIsAvailable; }

        virtual bool CheckRobotsTxt() const override;

        virtual FString GetLastError() const override { return LastError; }

    protected:
        /** 设置错误信息 */
        void SetLastError(const FString &Error) { LastError = Error; }

        /** 初始化User-Agent池 */
        void InitUserAgentPool();
    };
} // namespace LetNewsTool