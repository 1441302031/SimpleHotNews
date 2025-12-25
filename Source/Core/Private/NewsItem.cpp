// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Core/Public/NewsItem.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <functional>
#include <unordered_set>

namespace LetNewsTool
{
    // ============================================================================
    // MD5 哈希实现（简化版）
    // ============================================================================
    namespace
    {
        /**
         * 简单的哈希函数用于生成新闻ID
         * 生产环境建议使用 OpenSSL 或其他加密库的 MD5
         */
        FString ComputeSimpleHash(const FString &Input)
        {
            std::hash<std::string> Hasher;
            size_t HashValue = Hasher(Input);

            std::stringstream SS;
            SS << std::hex << std::setfill('0') << std::setw(16) << HashValue;

            // 扩展到32位（模拟MD5长度）
            FString Result = SS.str();
            while (Result.length() < 32)
            {
                HashValue = Hasher(Result);
                std::stringstream SS2;
                SS2 << std::hex << std::setfill('0') << std::setw(16) << HashValue;
                Result += SS2.str();
            }

            return Result.substr(0, 32);
        }

        /**
         * 获取当前UTC时间戳
         */
        int64 GetCurrentTimestamp()
        {
            auto Now = std::chrono::system_clock::now();
            auto Duration = Now.time_since_epoch();
            return std::chrono::duration_cast<std::chrono::seconds>(Duration).count();
        }

        /**
         * 转义JSON字符串
         */
        FString EscapeJsonString(const FString &Input)
        {
            FString Output;
            Output.reserve(Input.size() * 2);

            for (char C: Input)
            {
                switch (C)
                {
                    case '"': Output += "\\\"";
                        break;
                    case '\\': Output += "\\\\";
                        break;
                    case '\b': Output += "\\b";
                        break;
                    case '\f': Output += "\\f";
                        break;
                    case '\n': Output += "\\n";
                        break;
                    case '\r': Output += "\\r";
                        break;
                    case '\t': Output += "\\t";
                        break;
                    default:
                        if (static_cast<unsigned char>(C) < 0x20)
                        {
                            std::stringstream SS;
                            SS << "\\u" << std::hex << std::setfill('0') << std::setw(4)
                                    << static_cast<int>(static_cast<unsigned char>(C));
                            Output += SS.str();
                        } else
                        {
                            Output += C;
                        }
                        break;
                }
            }

            return Output;
        }
    } // anonymous namespace

    // ============================================================================
    // FNewsItem 实现
    // ============================================================================

    void FNewsItem::GenerateId()
    {
        if (!Url.empty())
        {
            Id = ComputeSimpleHash(Url);
        } else if (!Title.empty())
        {
            // 如果没有URL，使用标题+平台生成ID
            FString Source = Title + "_" + std::to_string(static_cast<int>(Platform));
            Id = ComputeSimpleHash(Source);
        }
    }

    FString FNewsItem::ToJson() const
    {
        std::stringstream SS;

        SS << "{\n";
        SS << "  \"id\": \"" << EscapeJsonString(Id) << "\",\n";
        SS << "  \"title\": \"" << EscapeJsonString(Title) << "\",\n";
        SS << "  \"content\": \"" << EscapeJsonString(Content) << "\",\n";
        SS << "  \"summary\": \"" << EscapeJsonString(Summary) << "\",\n";
        SS << "  \"author\": \"" << EscapeJsonString(Author) << "\",\n";
        SS << "  \"platform\": " << static_cast<int>(Platform) << ",\n";
        SS << "  \"platformName\": \"" << EscapeJsonString(PlatformName) << "\",\n";
        SS << "  \"url\": \"" << EscapeJsonString(Url) << "\",\n";

        // 图片URL数组
        SS << "  \"imageUrls\": [";
        for (size_t i = 0; i < ImageUrls.size(); ++i)
        {
            if (i > 0) SS << ", ";
            SS << "\"" << EscapeJsonString(ImageUrls[i]) << "\"";
        }
        SS << "],\n";

        SS << "  \"publishTime\": " << PublishTime << ",\n";
        SS << "  \"crawlTime\": " << CrawlTime << ",\n";
        SS << "  \"hotValue\": " << HotValue << ",\n";
        SS << "  \"readCount\": " << ReadCount << ",\n";
        SS << "  \"likeCount\": " << LikeCount << ",\n";
        SS << "  \"commentCount\": " << CommentCount << ",\n";
        SS << "  \"rank\": " << Rank << ",\n";
        SS << "  \"status\": " << static_cast<int>(Status) << ",\n";
        SS << "  \"isValid\": " << (bIsValid ? "true" : "false") << ",\n";
        SS << "  \"errorMessage\": \"" << EscapeJsonString(ErrorMessage) << "\"\n";
        SS << "}";

        return SS.str();
    }

    TOptional<FNewsItem> FNewsItem::FromJson(const FString &JsonString)
    {
        // 简化的JSON解析（生产环境应使用 RapidJSON）
        // 这里提供基本框架，实际解析需要依赖第三方库

        FNewsItem Item;

        // TODO: 使用 RapidJSON 实现完整解析
        // 这里仅返回空值表示解析未实现
        if (JsonString.empty())
        {
            return std::nullopt;
        }

        // 占位实现 - 需要集成 RapidJSON
        return std::nullopt;
    }

    // ============================================================================
    // FNewsItemList 实现
    // ============================================================================

    void FNewsItemList::SortByHotValue()
    {
        std::sort(Items.begin(), Items.end(),
                  [](const FNewsItem &A, const FNewsItem &B)
                  {
                      return A.HotValue > B.HotValue;
                  });
    }

    TArray<FNewsItem> FNewsItemList::GetTopN(int32 N) const
    {
        TArray<FNewsItem> Result;

        if (N <= 0)
        {
            return Result;
        }

        // 创建排序副本
        TArray<FNewsItem> Sorted = Items;
        std::sort(Sorted.begin(), Sorted.end(),
                  [](const FNewsItem &A, const FNewsItem &B)
                  {
                      return A.HotValue > B.HotValue;
                  });

        // 取前N条
        int32 Count = std::min(N, static_cast<int32>(Sorted.size()));
        Result.reserve(Count);

        for (int32 i = 0; i < Count; ++i)
        {
            Result.push_back(Sorted[i]);
        }

        return Result;
    }

    void FNewsItemList::RemoveDuplicates()
    {
        std::unordered_set<FString> SeenIds;
        TArray<FNewsItem> UniqueItems;

        for (auto &Item: Items)
        {
            // 确保有ID
            if (Item.Id.empty())
            {
                Item.GenerateId();
            }

            // 检查是否重复
            if (SeenIds.find(Item.Id) == SeenIds.end())
            {
                SeenIds.insert(Item.Id);
                UniqueItems.push_back(std::move(Item));
            }
        }

        Items = std::move(UniqueItems);

        // 更新计数
        TotalCount = static_cast<int32>(Items.size());
        ValidCount = 0;
        for (const auto &Item: Items)
        {
            if (Item.bIsValid)
            {
                ValidCount++;
            }
        }
    }
} // namespace LetNewsTool