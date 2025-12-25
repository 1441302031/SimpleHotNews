// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"
#include "Core/Public/NewsItem.h"

namespace LetNewsTool
{
    /**
 * FStorageConfig - 存储配置
 */
    struct LNT_API FStorageConfig
    {
        /** 存储类型 */
        EStorageType Type = EStorageType::JSON;

        /** 存储路径（本地文件存储） */
        FString Path = "Data/Export";

        /** 数据库连接字符串 */
        FString ConnectionString;

        /** 数据库名 */
        FString DatabaseName;

        /** 表名/集合名 */
        FString TableName = "hot_news";

        /** 是否批量写入 */
        bool bBatchWrite = true;

        /** 批量写入大小 */
        int32 BatchSize = 100;

        /** 是否压缩存储 */
        bool bCompress = false;

        /** 文件轮转大小（MB） */
        int32 RotateSizeMB = 100;
    };

    /**
 * FQueryFilter - 查询过滤器
 */
    struct LNT_API FQueryFilter
    {
        /** 平台过滤 */
        TOptional<EPlatformType> Platform;

        /** 时间范围起始 */
        TOptional<int64> StartTime;

        /** 时间范围结束 */
        TOptional<int64> EndTime;

        /** 热度阈值 */
        TOptional<int64> MinHotValue;

        /** 关键词 */
        TOptional<FString> Keyword;

        /** 排序字段 */
        FString OrderBy = "CrawlTime";

        /** 是否降序 */
        bool bDescending = true;

        /** 分页偏移 */
        int32 Offset = 0;

        /** 分页大小 */
        int32 Limit = 100;
    };

    /**
 * IStorageProvider - 存储提供者接口
 */
    class LNT_API IStorageProvider
    {
    public:
        virtual ~IStorageProvider() = default;

        // ========================================================================
        // 生命周期
        // ========================================================================

        /** 初始化存储 */
        virtual bool Initialize(const FStorageConfig &Config) = 0;

        /** 关闭存储 */
        virtual void Shutdown() = 0;

        /** 是否已连接 */
        virtual bool IsConnected() const = 0;

        // ========================================================================
        // 写入操作
        // ========================================================================

        /**
     * 保存单条新闻
     * @param Item 新闻项
     * @return 是否成功
     */
        virtual bool Save(const FNewsItem &Item) = 0;

        /**
     * 批量保存新闻
     * @param Items 新闻列表
     * @return 成功保存的数量
     */
        virtual int32 SaveBatch(const TArray<FNewsItem> &Items) = 0;

        /**
     * 更新新闻
     * @param Item 新闻项
     * @return 是否成功
     */
        virtual bool Update(const FNewsItem &Item) = 0;

        /**
     * 删除新闻
     * @param Id 新闻ID
     * @return 是否成功
     */
        virtual bool Delete(const FString &Id) = 0;

        // ========================================================================
        // 读取操作
        // ========================================================================

        /**
     * 根据ID获取新闻
     * @param Id 新闻ID
     * @return 新闻项（如果存在）
     */
        virtual TOptional<FNewsItem> GetById(const FString &Id) = 0;

        /**
     * 根据URL获取新闻
     * @param Url 新闻URL
     * @return 新闻项（如果存在）
     */
        virtual TOptional<FNewsItem> GetByUrl(const FString &Url) = 0;

        /**
     * 查询新闻
     * @param Filter 查询过滤器
     * @return 新闻列表
     */
        virtual TArray<FNewsItem> Query(const FQueryFilter &Filter) = 0;

        /**
     * 获取新闻总数
     * @param Filter 查询过滤器
     * @return 数量
     */
        virtual int64 Count(const FQueryFilter &Filter) = 0;

        // ========================================================================
        // 去重
        // ========================================================================

        /**
     * 检查是否存在
     * @param Id 新闻ID
     * @return 是否存在
     */
        virtual bool Exists(const FString &Id) = 0;

        /**
     * 批量检查是否存在
     * @param Ids ID列表
     * @return 已存在的ID列表
     */
        virtual TArray<FString> ExistsBatch(const TArray<FString> &Ids) = 0;

        // ========================================================================
        // 导出
        // ========================================================================

        /**
     * 导出为JSON文件
     * @param Filter 查询过滤器
     * @param FilePath 文件路径
     * @return 是否成功
     */
        virtual bool ExportToJson(const FQueryFilter &Filter, const FString &FilePath) = 0;

        /**
     * 导出为CSV文件
     * @param Filter 查询过滤器
     * @param FilePath 文件路径
     * @return 是否成功
     */
        virtual bool ExportToCsv(const FQueryFilter &Filter, const FString &FilePath) = 0;

        // ========================================================================
        // 维护
        // ========================================================================

        /** 刷新缓冲区 */
        virtual void Flush() = 0;

        /** 清理过期数据 */
        virtual int32 CleanupExpired(int64 BeforeTime) = 0;

        /** 获取存储统计 */
        virtual FString GetStorageStats() const = 0;
    };

    /**
 * FJsonStorageProvider - JSON文件存储实现
 */
    class LNT_API FJsonStorageProvider : public IStorageProvider
    {
    public:
        FJsonStorageProvider() = default;

        virtual ~FJsonStorageProvider() override;

        // IStorageProvider 接口实现
        virtual bool Initialize(const FStorageConfig &Config) override;

        virtual void Shutdown() override;

        virtual bool IsConnected() const override { return bInitialized; }

        virtual bool Save(const FNewsItem &Item) override;

        virtual int32 SaveBatch(const TArray<FNewsItem> &Items) override;

        virtual bool Update(const FNewsItem &Item) override;

        virtual bool Delete(const FString &Id) override;

        virtual TOptional<FNewsItem> GetById(const FString &Id) override;

        virtual TOptional<FNewsItem> GetByUrl(const FString &Url) override;

        virtual TArray<FNewsItem> Query(const FQueryFilter &Filter) override;

        virtual int64 Count(const FQueryFilter &Filter) override;

        virtual bool Exists(const FString &Id) override;

        virtual TArray<FString> ExistsBatch(const TArray<FString> &Ids) override;

        virtual bool ExportToJson(const FQueryFilter &Filter, const FString &FilePath) override;

        virtual bool ExportToCsv(const FQueryFilter &Filter, const FString &FilePath) override;

        virtual void Flush() override;

        virtual int32 CleanupExpired(int64 BeforeTime) override;

        virtual FString GetStorageStats() const override;

    private:
        /** 获取当前存储文件路径 */
        FString GetCurrentFilePath() const;

        /** 检查是否需要轮转文件 */
        bool ShouldRotate() const;

        /** 执行文件轮转 */
        void RotateFile();

    private:
        FStorageConfig Config;
        bool bInitialized = false;

        /** 写入缓冲区 */
        TArray<FNewsItem> WriteBuffer;

        /** 当前文件索引 */
        int32 CurrentFileIndex = 0;
    };

    /**
 * FStorageManager - 存储管理器
 */
    class LNT_API FStorageManager
    {
    public:
        /** 单例获取 */
        static FStorageManager &Get();

        /** 初始化 */
        bool Initialize(const FStorageConfig &Config);

        /** 关闭 */
        void Shutdown();

        /** 获取存储提供者 */
        IStorageProvider *GetProvider() const { return Provider.get(); }

        /**
     * 创建存储提供者
     * @param Type 存储类型
     * @return 存储提供者
     */
        static TUniquePtr<IStorageProvider> CreateProvider(EStorageType Type);

    private:
        FStorageManager() = default;

        ~FStorageManager() = default;

        TUniquePtr<IStorageProvider> Provider;
    };
} // namespace LetNewsTool