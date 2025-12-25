// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

/**
 * Parser 模块单元测试
 */

#include "Parser/Public/IParser.h"

#include <iostream>

using namespace LetNewsTool;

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
// FContentCleaner 测试
// ============================================================================

TEST(ContentCleaner_RemoveHtmlTags_Simple)
{
    FString Input = "<p>Hello World</p>";
    FString Output = FContentCleaner::RemoveHtmlTags(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_RemoveHtmlTags_Nested)
{
    FString Input = "<div><p>Hello <b>World</b></p></div>";
    FString Output = FContentCleaner::RemoveHtmlTags(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_RemoveHtmlTags_Script)
{
    FString Input = "Before<script>alert('test');</script>After";
    FString Output = FContentCleaner::RemoveHtmlTags(Input);

    // script 标签内容应被移除
    EXPECT_TRUE(Output.find("alert") == FString::npos);
    EXPECT_TRUE(Output.find("Before") != FString::npos);
    EXPECT_TRUE(Output.find("After") != FString::npos);

    return true;
}

TEST(ContentCleaner_RemoveHtmlTags_Style)
{
    FString Input = "Text<style>.class{color:red}</style>More";
    FString Output = FContentCleaner::RemoveHtmlTags(Input);

    EXPECT_TRUE(Output.find("color") == FString::npos);

    return true;
}

TEST(ContentCleaner_RemoveHtmlTags_Empty)
{
    FString Input = "";
    FString Output = FContentCleaner::RemoveHtmlTags(Input);

    EXPECT_TRUE(Output.empty());

    return true;
}

TEST(ContentCleaner_TrimWhitespace)
{
    FString Input = "  Hello   World  ";
    FString Output = FContentCleaner::TrimWhitespace(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_TrimWhitespace_Newlines)
{
    FString Input = "Hello\n\n\nWorld";
    FString Output = FContentCleaner::TrimWhitespace(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_TrimWhitespace_Tabs)
{
    FString Input = "Hello\t\tWorld";
    FString Output = FContentCleaner::TrimWhitespace(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_RemoveSpecialChars)
{
    FString Input = "Hello\x01\x02World";
    FString Output = FContentCleaner::RemoveSpecialChars(Input);

    EXPECT_EQ(Output, "HelloWorld");

    return true;
}

TEST(ContentCleaner_RemoveSpecialChars_PreserveChinese)
{
    FString Input = "你好世界Hello";
    FString Output = FContentCleaner::RemoveSpecialChars(Input);

    EXPECT_EQ(Output, "你好世界Hello");

    return true;
}

TEST(ContentCleaner_NormalizeLineBreaks)
{
    FString Input = "Line1\r\nLine2\rLine3\n\n\nLine4";
    FString Output = FContentCleaner::NormalizeLineBreaks(Input);

    // \r\n 和 \r 都应转为 \n，连续换行应合并
    EXPECT_TRUE(Output.find("\r") == FString::npos);
    EXPECT_TRUE(Output.find("\n\n") == FString::npos);

    return true;
}

TEST(ContentCleaner_DecodeHtmlEntities_Basic)
{
    FString Input = "&lt;div&gt;";
    FString Output = FContentCleaner::DecodeHtmlEntities(Input);

    EXPECT_EQ(Output, "<div>");

    return true;
}

TEST(ContentCleaner_DecodeHtmlEntities_Amp)
{
    FString Input = "A &amp; B";
    FString Output = FContentCleaner::DecodeHtmlEntities(Input);

    EXPECT_EQ(Output, "A & B");

    return true;
}

TEST(ContentCleaner_DecodeHtmlEntities_Nbsp)
{
    FString Input = "Hello&nbsp;World";
    FString Output = FContentCleaner::DecodeHtmlEntities(Input);

    EXPECT_EQ(Output, "Hello World");

    return true;
}

TEST(ContentCleaner_DecodeHtmlEntities_Quote)
{
    FString Input = "&quot;quoted&quot;";
    FString Output = FContentCleaner::DecodeHtmlEntities(Input);

    EXPECT_EQ(Output, "\"quoted\"");

    return true;
}

TEST(ContentCleaner_DecodeHtmlEntities_Chinese)
{
    FString Input = "&ldquo;中文&rdquo;";
    FString Output = FContentCleaner::DecodeHtmlEntities(Input);

    EXPECT_TRUE(Output.find("中文") != FString::npos);

    return true;
}

TEST(ContentCleaner_CleanContent_Combined)
{
    FString Input = "<p>  Hello &amp; <b>World</b>!  </p>";
    FString Output = FContentCleaner::CleanContent(Input);

    EXPECT_EQ(Output, "Hello & World!");

    return true;
}

TEST(ContentCleaner_ParseTimeToTimestamp_Standard)
{
    FString Input = "2024-01-15 10:30:00";
    int64 Timestamp = FContentCleaner::ParseTimeToTimestamp(Input);

    EXPECT_GT(Timestamp, 0);

    return true;
}

TEST(ContentCleaner_ParseTimeToTimestamp_Chinese)
{
    FString Input = "2024年01月15日 10:30:00";
    int64 Timestamp = FContentCleaner::ParseTimeToTimestamp(Input);

    EXPECT_GT(Timestamp, 0);

    return true;
}

TEST(ContentCleaner_ParseTimeToTimestamp_Relative)
{
    FString Input = "3分钟前";
    int64 Timestamp = FContentCleaner::ParseTimeToTimestamp(Input);

    // 应该返回接近当前时间的时间戳
    EXPECT_GT(Timestamp, 0);

    return true;
}

TEST(ContentCleaner_ParseTimeToTimestamp_RelativeHours)
{
    FString Input = "2小时前";
    int64 Timestamp = FContentCleaner::ParseTimeToTimestamp(Input);

    EXPECT_GT(Timestamp, 0);

    return true;
}

TEST(ContentCleaner_ParseTimeToTimestamp_Invalid)
{
    FString Input = "invalid date";
    int64 Timestamp = FContentCleaner::ParseTimeToTimestamp(Input);

    EXPECT_EQ(Timestamp, 0);

    return true;
}

// ============================================================================
// FDefaultParser 测试
// ============================================================================

TEST(DefaultParser_SelectByRegex_Simple)
{
    FDefaultParser Parser;

    FString Content = "Email: test@example.com and another@test.org";
    FString Pattern = R"([\w.]+@[\w.]+\.\w+)";

    auto Matches = Parser.SelectByRegex(Content, Pattern);

    EXPECT_EQ(Matches.size(), 2);

    return true;
}

TEST(DefaultParser_SelectByRegex_CaptureGroup)
{
    FDefaultParser Parser;

    FString Content = "<title>Hello World</title>";
    FString Pattern = R"(<title>([^<]+)</title>)";

    auto Matches = Parser.SelectByRegex(Content, Pattern);

    EXPECT_EQ(Matches.size(), 1);
    EXPECT_EQ(Matches[0], "Hello World");

    return true;
}

TEST(DefaultParser_SelectByRegex_NoMatch)
{
    FDefaultParser Parser;

    FString Content = "No numbers here";
    FString Pattern = R"(\d+)";

    auto Matches = Parser.SelectByRegex(Content, Pattern);

    EXPECT_TRUE(Matches.empty());

    return true;
}

TEST(DefaultParser_SelectByCss_Class)
{
    FDefaultParser Parser;

    FString Html = R"(<div class="news-item">Content1</div><div class="news-item">Content2</div>)";

    auto Matches = Parser.SelectByCss(Html, ".news-item");

    // 应该找到两个匹配
    EXPECT_GT(Matches.size(), 0);

    return true;
}

// ============================================================================
// 注册函数
// ============================================================================

void RegisterParserTests()
{
    // 测试已通过静态初始化自动注册
}