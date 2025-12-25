// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

/**
 * Core 模块单元测试
 */

#include "Core/Public/CoreTypes.h"
#include "Core/Public/NewsItem.h"
#include "Core/Public/CrawlerConfig.h"

#include <iostream>
#include <cassert>

using namespace LetNewsTool;

// 使用简单测试框架
namespace SimpleTest
{
    bool RegisterTest(const std::string &Name, std::function<bool()> Func);
}

#define TEST(TestName) \
    bool TestName##_Impl(); \
    static bool TestName##_Registered = SimpleTest::RegisterTest(#TestName, TestName##_Impl); \
    bool TestName##_Impl()

#define EXPECT_TRUE(expr) if (!(expr)) { return false; }
#define EXPECT_FALSE(expr) if (expr) { return false; }
#define EXPECT_EQ(a, b) if ((a) != (b)) { return false; }
#define EXPECT_NE(a, b) if ((a) == (b)) { return false; }
#define EXPECT_GT(a, b) if (!((a) > (b))) { return false; }

// ============================================================================
// FNewsItem 测试
// ============================================================================

TEST(NewsItem_DefaultConstruction)
{
    FNewsItem Item;

    EXPECT_TRUE(Item.Id.empty());
    EXPECT_TRUE(Item.Title.empty());
    EXPECT_TRUE(Item.Content.empty());
    EXPECT_EQ(Item.Platform, EPlatformType::Unknown);
    EXPECT_EQ(Item.HotValue, 0);
    EXPECT_FALSE(Item.bIsValid);

    return true;
}

TEST(NewsItem_GenerateId)
{
    FNewsItem Item;
    Item.Url = "https://example.com/news/12345";

    Item.GenerateId();

    EXPECT_FALSE(Item.Id.empty());
    EXPECT_EQ(Item.Id.length(), 32); // MD5 哈希长度

    // 相同 URL 应生成相同 ID
    FNewsItem Item2;
    Item2.Url = "https://example.com/news/12345";
    Item2.GenerateId();

    EXPECT_EQ(Item.Id, Item2.Id);

    return true;
}

TEST(NewsItem_DifferentUrlsDifferentIds)
{
    FNewsItem Item1;
    Item1.Url = "https://example.com/news/1";
    Item1.GenerateId();

    FNewsItem Item2;
    Item2.Url = "https://example.com/news/2";
    Item2.GenerateId();

    EXPECT_NE(Item1.Id, Item2.Id);

    return true;
}

TEST(NewsItem_IsComplete)
{
    FNewsItem Item;

    // 不完整
    EXPECT_FALSE(Item.IsComplete());

    Item.Title = "测试标题";
    EXPECT_FALSE(Item.IsComplete());

    Item.Content = "测试内容";
    EXPECT_FALSE(Item.IsComplete());

    Item.PublishTime = 1703404800;
    EXPECT_TRUE(Item.IsComplete());

    return true;
}

TEST(NewsItem_ToJson)
{
    FNewsItem Item;
    Item.Id = "abc123";
    Item.Title = "测试新闻标题";
    Item.Content = "这是新闻内容";
    Item.Platform = EPlatformType::Sina;
    Item.PlatformName = "新浪新闻";
    Item.Url = "https://news.sina.com.cn/test";
    Item.HotValue = 12345;

    FString Json = Item.ToJson();

    EXPECT_TRUE(Json.find("abc123") != FString::npos);
    EXPECT_TRUE(Json.find("测试新闻标题") != FString::npos);
    EXPECT_TRUE(Json.find("12345") != FString::npos);

    return true;
}

TEST(NewsItem_Reset)
{
    FNewsItem Item;
    Item.Title = "测试";
    Item.HotValue = 100;
    Item.bIsValid = true;

    Item.Reset();

    EXPECT_TRUE(Item.Title.empty());
    EXPECT_EQ(Item.HotValue, 0);
    EXPECT_FALSE(Item.bIsValid);

    return true;
}

// ============================================================================
// FNewsItemList 测试
// ============================================================================

TEST(NewsItemList_Add)
{
    FNewsItemList List;

    FNewsItem Item1;
    Item1.Title = "新闻1";
    Item1.bIsValid = true;
    List.Add(Item1);

    FNewsItem Item2;
    Item2.Title = "新闻2";
    Item2.bIsValid = false;
    List.Add(Item2);

    EXPECT_EQ(List.TotalCount, 2);
    EXPECT_EQ(List.ValidCount, 1);
    EXPECT_EQ(List.Items.size(), 2);

    return true;
}

TEST(NewsItemList_SortByHotValue)
{
    FNewsItemList List;

    FNewsItem Item1;
    Item1.HotValue = 100;
    List.Items.push_back(Item1);
    FNewsItem Item2;
    Item2.HotValue = 500;
    List.Items.push_back(Item2);
    FNewsItem Item3;
    Item3.HotValue = 200;
    List.Items.push_back(Item3);

    List.SortByHotValue();

    EXPECT_EQ(List.Items[0].HotValue, 500);
    EXPECT_EQ(List.Items[1].HotValue, 200);
    EXPECT_EQ(List.Items[2].HotValue, 100);

    return true;
}

TEST(NewsItemList_GetTopN)
{
    FNewsItemList List;

    for (int i = 0; i < 10; ++i)
    {
        FNewsItem Item;
        Item.HotValue = i * 100;
        List.Items.push_back(Item);
    }

    auto Top3 = List.GetTopN(3);

    EXPECT_EQ(Top3.size(), 3);
    EXPECT_EQ(Top3[0].HotValue, 900);
    EXPECT_EQ(Top3[1].HotValue, 800);
    EXPECT_EQ(Top3[2].HotValue, 700);

    return true;
}

TEST(NewsItemList_RemoveDuplicates)
{
    FNewsItemList List;

    FNewsItem Item1;
    Item1.Url = "https://example.com/1";
    Item1.GenerateId();
    List.Items.push_back(Item1);

    FNewsItem Item2;
    Item2.Url = "https://example.com/1"; // 重复 URL
    Item2.GenerateId();
    List.Items.push_back(Item2);

    FNewsItem Item3;
    Item3.Url = "https://example.com/2";
    Item3.GenerateId();
    List.Items.push_back(Item3);

    List.RemoveDuplicates();

    EXPECT_EQ(List.Items.size(), 2);

    return true;
}

// ============================================================================
// FCrawlerConfig 测试
// ============================================================================

TEST(CrawlerConfig_GetDefault)
{
    FCrawlerConfig Config = FCrawlerConfig::GetDefault();

    EXPECT_EQ(Config.Name, "HotNewsCrawler");
    EXPECT_EQ(Config.MaxConcurrency, 10);
    EXPECT_EQ(Config.RequestTimeoutSec, 30);
    EXPECT_TRUE(Config.bRespectRobotsTxt);
    EXPECT_TRUE(Config.Schedule.bEnableSchedule);

    return true;
}

TEST(CrawlerConfig_Validate)
{
    FCrawlerConfig Config = FCrawlerConfig::GetDefault();

    EXPECT_TRUE(Config.Validate());

    // 无效的并发数
    Config.MaxConcurrency = 0;
    EXPECT_FALSE(Config.Validate());

    Config.MaxConcurrency = 10;

    // 无效的超时
    Config.RequestTimeoutSec = -1;
    EXPECT_FALSE(Config.Validate());

    return true;
}

TEST(CrawlerConfig_ValidateSchedule)
{
    FCrawlerConfig Config = FCrawlerConfig::GetDefault();

    Config.Schedule.StartHour = 25; // 无效
    EXPECT_FALSE(Config.Validate());

    Config.Schedule.StartHour = 8;
    Config.Schedule.EndHour = -1; // 无效
    EXPECT_FALSE(Config.Validate());

    return true;
}

TEST(CrawlerConfig_ValidateAlertThreshold)
{
    FCrawlerConfig Config = FCrawlerConfig::GetDefault();

    Config.AlertThreshold = 1.5f; // 无效，应 <= 1.0
    EXPECT_FALSE(Config.Validate());

    Config.AlertThreshold = -0.1f; // 无效，应 >= 0.0
    EXPECT_FALSE(Config.Validate());

    Config.AlertThreshold = 0.8f;
    EXPECT_TRUE(Config.Validate());

    return true;
}

// ============================================================================
// 注册函数
// ============================================================================

void RegisterCoreTests()
{
    // 测试已通过静态初始化自动注册
}