// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "IPlatformAdapter.h"

namespace LetNewsTool
{
    /**
 * FSinaPlatformAdapter - 新浪新闻平台适配器
 */
    class LNT_API FSinaPlatformAdapter : public FPlatformAdapterBase
    {
    public:
        /** 构造函数 */
        FSinaPlatformAdapter();

        /** 从配置构造 */
        explicit FSinaPlatformAdapter(const FPlatformConfig &InConfig);

        /** 析构函数 */
        virtual ~FSinaPlatformAdapter() override = default;

        // ========================================================================
        // IPlatformAdapter 接口实现
        // ========================================================================

        virtual FNewsItemList FetchHotList() override;

        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) override;

        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) override;

        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) override;

        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) override;

    private:
        /** 初始化默认配置 */
        void InitDefaultConfig();

        /** 解析热点列表HTML */
        FNewsItemList ParseHotListHtml(const FString &Html);

        /** 解析新闻详情HTML */
        TOptional<FNewsItem> ParseDetailHtml(const FString &Html);

        /** 提取热度值 */
        int64 ExtractHotValue(const FString &HotText);

        /** 解析发布时间 */
        int64 ParsePublishTime(const FString &TimeText);
    };

    /**
 * FTencentPlatformAdapter - 腾讯新闻平台适配器
 */
    class LNT_API FTencentPlatformAdapter : public FPlatformAdapterBase
    {
    public:
        FTencentPlatformAdapter();

        explicit FTencentPlatformAdapter(const FPlatformConfig &InConfig);

        virtual ~FTencentPlatformAdapter() override = default;

        virtual FNewsItemList FetchHotList() override;

        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) override;

        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) override;

        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) override;

        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) override;

    private:
        void InitDefaultConfig();
    };

    /**
 * FNetEasePlatformAdapter - 网易新闻平台适配器
 */
    class LNT_API FNetEasePlatformAdapter : public FPlatformAdapterBase
    {
    public:
        FNetEasePlatformAdapter();

        explicit FNetEasePlatformAdapter(const FPlatformConfig &InConfig);

        virtual ~FNetEasePlatformAdapter() override = default;

        virtual FNewsItemList FetchHotList() override;

        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) override;

        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) override;

        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) override;

        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) override;

    private:
        void InitDefaultConfig();
    };

    /**
 * FToutiaoPlatformAdapter - 今日头条平台适配器
 */
    class LNT_API FToutiaoPlatformAdapter : public FPlatformAdapterBase
    {
    public:
        FToutiaoPlatformAdapter();

        explicit FToutiaoPlatformAdapter(const FPlatformConfig &InConfig);

        virtual ~FToutiaoPlatformAdapter() override = default;

        virtual FNewsItemList FetchHotList() override;

        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) override;

        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) override;

        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) override;

        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) override;

    private:
        void InitDefaultConfig();

        /** 解析JSON响应 */
        FNewsItemList ParseHotListJson(const FString &Json);
    };

    /**
 * FThePaperPlatformAdapter - 澎湃新闻平台适配器
 */
    class LNT_API FThePaperPlatformAdapter : public FPlatformAdapterBase
    {
    public:
        FThePaperPlatformAdapter();

        explicit FThePaperPlatformAdapter(const FPlatformConfig &InConfig);

        virtual ~FThePaperPlatformAdapter() override = default;

        virtual FNewsItemList FetchHotList() override;

        virtual TOptional<FNewsItem> FetchDetail(const FString &Url) override;

        virtual void FetchHotListAsync(TFunction<void(FNewsItemList)> Callback) override;

        virtual FNewsItemList ParseHotListResponse(const FString &ResponseBody) override;

        virtual TOptional<FNewsItem> ParseDetailResponse(const FString &ResponseBody) override;

    private:
        void InitDefaultConfig();
    };

    /**
 * FPlatformAdapterFactory - 平台适配器工厂
 */
    class LNT_API FPlatformAdapterFactory
    {
    public:
        /**
     * 创建平台适配器
     * @param Type 平台类型
     * @return 平台适配器实例
     */
        static TSharedPtr<IPlatformAdapter> Create(EPlatformType Type);

        /**
     * 从配置创建平台适配器
     * @param Config 平台配置
     * @return 平台适配器实例
     */
        static TSharedPtr<IPlatformAdapter> CreateFromConfig(const FPlatformConfig &Config);

        /**
     * 创建所有已配置的平台适配器
     * @param ConfigPath 平台配置文件路径
     * @return 平台适配器列表
     */
        static TArray<TSharedPtr<IPlatformAdapter> > CreateAllFromConfig(const FString &ConfigPath);
    };
} // namespace LetNewsTool