// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "CoreTypes.h"

namespace LetNewsTool
{
    /**
 * FNewsItem - 新闻数据结构
 * 存储抓取到的新闻核心字段
 */
    struct LNT_API FNewsItem
    {
    public:
        /** 唯一标识符（基于URL的MD5哈希） */
        FString Id;

        /** 新闻标题 */
        FString Title;

        /** 新闻正文 */
        FString Content;

        /** 新闻摘要 */
        FString Summary;

        /** 作者 */
        FString Author;

        /** 来源平台 */
        EPlatformType Platform = EPlatformType::Unknown;

        /** 来源平台名称 */
        FString PlatformName;

        /** 原始URL */
        FString Url;

        /** 配图链接列表 */
        TArray<FString> ImageUrls;

        /** 发布时间（UTC时间戳） */
        int64 PublishTime = 0;

        /** 抓取时间（UTC时间戳） */
        int64 CrawlTime = 0;

        /** 热度值 */
        int64 HotValue = 0;

        /** 阅读量 */
        int64 ReadCount = 0;

        /** 点赞数 */
        int64 LikeCount = 0;

        /** 评论数 */
        int64 CommentCount = 0;

        /** 热搜排名（0表示未上榜） */
        int32 Rank = 0;

        /** 数据状态 */
        EDataStatus Status = EDataStatus::Valid;

        /** 数据是否有效 */
        bool bIsValid = false;

        /** 错误信息（如果抓取失败） */
        FString ErrorMessage;

    public:
        /** 默认构造函数 */
        FNewsItem() = default;

        /** 检查核心字段是否完整 */
        bool IsComplete() const
        {
            return !Title.empty() && !Content.empty() && PublishTime > 0;
        }

        /** 生成唯一ID（基于URL的哈希） */
        void GenerateId();

        /** 转换为JSON字符串 */
        FString ToJson() const;

        /** 从JSON字符串解析 */
        static TOptional<FNewsItem> FromJson(const FString &JsonString);

        /** 重置数据 */
        void Reset()
        {
            *this = FNewsItem();
        }
    };

    /**
 * FNewsItemList - 新闻列表
 */
    struct LNT_API FNewsItemList
    {
    public:
        /** 新闻项目列表 */
        TArray<FNewsItem> Items;

        /** 平台类型 */
        EPlatformType Platform = EPlatformType::Unknown;

        /** 抓取时间 */
        int64 CrawlTime = 0;

        /** 总数量 */
        int32 TotalCount = 0;

        /** 有效数量 */
        int32 ValidCount = 0;

    public:
        /** 添加新闻项目 */
        void Add(const FNewsItem &Item)
        {
            Items.push_back(Item);
            TotalCount++;
            if (Item.bIsValid)
            {
                ValidCount++;
            }
        }

        /** 按热度排序 */
        void SortByHotValue();

        /** 获取前N条热点 */
        TArray<FNewsItem> GetTopN(int32 N) const;

        /** 去重 */
        void RemoveDuplicates();
    };
} // namespace LetNewsTool