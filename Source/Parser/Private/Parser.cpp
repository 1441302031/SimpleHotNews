// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Parser/Public/IParser.h"
#include "Core/Public/LogManager.h"

#include <regex>
#include <sstream>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <cctype>

namespace LetNewsTool
{
    // ============================================================================
    // FParserConfig 实现
    // ============================================================================

    TOptional<FParserConfig> FParserConfig::LoadFromFile(const FString &FilePath)
    {
        std::ifstream File(FilePath);
        if (!File.is_open())
        {
            LNT_LOG_ERROR("无法打开解析配置文件: {}", FilePath);
            return std::nullopt;
        }

        std::stringstream Buffer;
        Buffer << File.rdbuf();
        FString JsonContent = Buffer.str();
        File.close();

        // TODO: 使用 RapidJSON 解析配置
        // 这里返回默认配置
        FParserConfig Config;

        LNT_LOG_INFO("加载解析配置: {}", FilePath);

        return Config;
    }

    // ============================================================================
    // FContentCleaner 实现
    // ============================================================================

    FString FContentCleaner::RemoveHtmlTags(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        FString Result;
        Result.reserve(Content.size());

        bool bInTag = false;
        bool bInScript = false;
        bool bInStyle = false;

        size_t i = 0;
        while (i < Content.size())
        {
            char C = Content[i];

            if (C == '<')
            {
                // 检查是否是 script 或 style 标签
                FString LowerContent = Content.substr(i, 10);
                std::transform(LowerContent.begin(), LowerContent.end(),
                               LowerContent.begin(), ::tolower);

                if (LowerContent.find("<script") == 0)
                {
                    bInScript = true;
                } else if (LowerContent.find("</script") == 0)
                {
                    bInScript = false;
                } else if (LowerContent.find("<style") == 0)
                {
                    bInStyle = true;
                } else if (LowerContent.find("</style") == 0)
                {
                    bInStyle = false;
                }

                bInTag = true;
            } else if (C == '>')
            {
                bInTag = false;
            } else if (!bInTag && !bInScript && !bInStyle)
            {
                Result += C;
            }

            ++i;
        }

        return Result;
    }

    FString FContentCleaner::TrimWhitespace(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        FString Result;
        Result.reserve(Content.size());

        bool bLastWasSpace = true; // 避免开头的空格

        for (char C: Content)
        {
            if (std::isspace(static_cast<unsigned char>(C)))
            {
                if (!bLastWasSpace)
                {
                    Result += ' ';
                    bLastWasSpace = true;
                }
            } else
            {
                Result += C;
                bLastWasSpace = false;
            }
        }

        // 去除末尾空格
        while (!Result.empty() && std::isspace(static_cast<unsigned char>(Result.back())))
        {
            Result.pop_back();
        }

        return Result;
    }

    FString FContentCleaner::RemoveSpecialChars(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        FString Result;
        Result.reserve(Content.size());

        for (char C: Content)
        {
            unsigned char UC = static_cast<unsigned char>(C);

            // 保留可打印字符、中文字符（UTF-8 多字节）、常见标点
            if (UC >= 0x20 && UC < 0x7F)
            {
                // ASCII 可打印字符
                Result += C;
            } else if (UC >= 0x80)
            {
                // UTF-8 多字节字符（包括中文）
                Result += C;
            } else if (C == '\n' || C == '\t')
            {
                // 保留换行和制表符
                Result += C;
            }
        }

        return Result;
    }

    FString FContentCleaner::NormalizeLineBreaks(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        FString Result;
        Result.reserve(Content.size());

        bool bLastWasNewline = false;

        for (size_t i = 0; i < Content.size(); ++i)
        {
            char C = Content[i];

            if (C == '\r')
            {
                // 跳过 \r，统一使用 \n
                continue;
            } else if (C == '\n')
            {
                if (!bLastWasNewline)
                {
                    Result += '\n';
                    bLastWasNewline = true;
                }
                // 跳过连续的换行符
            } else
            {
                Result += C;
                bLastWasNewline = false;
            }
        }

        return Result;
    }

    FString FContentCleaner::DecodeHtmlEntities(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        FString Result = Content;

        // 常见 HTML 实体替换
        static const std::vector<std::pair<FString, FString> > Entities = {
            {"&nbsp;", " "},
            {"&amp;", "&"},
            {"&lt;", "<"},
            {"&gt;", ">"},
            {"&quot;", "\""},
            {"&apos;", "'"},
            {"&#39;", "'"},
            {"&mdash;", "-"},
            {"&ndash;", "-"},
            {"&hellip;", "..."},
            {"&copy;", "(c)"},
            {"&reg;", "(R)"},
            {"&trade;", "(TM)"},
            {"&ldquo;", "\""},
            {"&rdquo;", "\""},
            {"&lsquo;", "'"},
            {"&rsquo;", "'"},
        };

        for (const auto &Entity: Entities)
        {
            size_t Pos = 0;
            while ((Pos = Result.find(Entity.first, Pos)) != FString::npos)
            {
                Result.replace(Pos, Entity.first.length(), Entity.second);
                Pos += Entity.second.length();
            }
        }

        // 处理数字实体 &#NNN;
        std::regex NumericEntity("&#(\\d+);");
        std::string ResultStr = Result;
        std::smatch Match;

        while (std::regex_search(ResultStr, Match, NumericEntity))
        {
            int Code = std::stoi(Match[1].str());
            FString Replacement;

            if (Code < 128)
            {
                Replacement = static_cast<char>(Code);
            } else
            {
                // 简单处理 Unicode 码点
                Replacement = "?";
            }

            ResultStr = Match.prefix().str() + Replacement + Match.suffix().str();
        }

        return ResultStr;
    }

    FString FContentCleaner::CleanContent(const FString &Content)
    {
        if (Content.empty())
        {
            return "";
        }

        // 清洗流程
        FString Result = Content;

        // 1. 去除 HTML 标签
        Result = RemoveHtmlTags(Result);

        // 2. 解码 HTML 实体
        Result = DecodeHtmlEntities(Result);

        // 3. 去除特殊字符
        Result = RemoveSpecialChars(Result);

        // 4. 统一换行符
        Result = NormalizeLineBreaks(Result);

        // 5. 去除多余空格
        Result = TrimWhitespace(Result);

        return Result;
    }

    int64 FContentCleaner::ParseTimeToTimestamp(const FString &TimeStr, const FString &Format)
    {
        if (TimeStr.empty())
        {
            return 0;
        }

        std::tm TM = {};
        std::istringstream SS(TimeStr);

        // 尝试常见格式
        std::vector<FString> Formats;

        if (!Format.empty())
        {
            Formats.push_back(Format);
        }

        // 添加常见格式
        Formats.insert(Formats.end(), {
                           "%Y-%m-%d %H:%M:%S",
                           "%Y/%m/%d %H:%M:%S",
                           "%Y年%m月%d日 %H:%M:%S",
                           "%Y-%m-%d %H:%M",
                           "%Y/%m/%d %H:%M",
                           "%Y-%m-%d",
                           "%Y/%m/%d",
                           "%Y年%m月%d日",
                           "%m-%d %H:%M",
                           "%H:%M"
                       });

        for (const auto &Fmt: Formats)
        {
            SS.clear();
            SS.str(TimeStr);
            TM = {};

            SS >> std::get_time(&TM, Fmt.c_str());

            if (!SS.fail())
            {
                // 如果没有年份，使用当前年份
                if (TM.tm_year == 0)
                {
                    auto Now = std::chrono::system_clock::now();
                    auto TimeT = std::chrono::system_clock::to_time_t(Now);
                    std::tm CurrentTM;
#ifdef _WIN32
                    localtime_s(&CurrentTM, &TimeT);
#else
                    localtime_r(&TimeT, &CurrentTM);
#endif
                    TM.tm_year = CurrentTM.tm_year;
                }

                // 转换为时间戳
                std::time_t TimeT = std::mktime(&TM);
                return static_cast<int64>(TimeT);
            }
        }

        // 尝试解析相对时间（如 "3分钟前"、"2小时前"）
        std::regex RelativeTimePattern(R"((\d+)\s*(秒|分钟|小时|天|周|月|年)\s*前)");
        std::smatch Match;
        std::string TimeStrStd = TimeStr;

        if (std::regex_search(TimeStrStd, Match, RelativeTimePattern))
        {
            int Value = std::stoi(Match[1].str());
            FString Unit = Match[2].str();

            auto Now = std::chrono::system_clock::now();
            std::chrono::seconds Offset(0);

            if (Unit == "秒")
            {
                Offset = std::chrono::seconds(Value);
            } else if (Unit == "分钟")
            {
                Offset = std::chrono::seconds(Value * 60);
            } else if (Unit == "小时")
            {
                Offset = std::chrono::seconds(Value * 3600);
            } else if (Unit == "天")
            {
                Offset = std::chrono::seconds(Value * 86400);
            } else if (Unit == "周")
            {
                Offset = std::chrono::seconds(Value * 604800);
            } else if (Unit == "月")
            {
                Offset = std::chrono::seconds(Value * 2592000); // 约30天
            } else if (Unit == "年")
            {
                Offset = std::chrono::seconds(Value * 31536000); // 约365天
            }

            auto TargetTime = Now - Offset;
            return std::chrono::duration_cast<std::chrono::seconds>(
                TargetTime.time_since_epoch()).count();
        }

        LNT_LOG_WARNING("无法解析时间字符串: {}", TimeStr);
        return 0;
    }

    // ============================================================================
    // FDefaultParser 实现
    // ============================================================================

    FNewsItemList FDefaultParser::ParseHtml(const FString &Html, const FParserConfig &Config)
    {
        FNewsItemList Result;
        Result.Platform = Config.Platform;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        if (Html.empty() || Config.ListItemSelector.empty())
        {
            return Result;
        }

        // 使用 CSS 选择器提取列表项
        TArray<FString> ListItems = SelectByCss(Html, Config.ListItemSelector);

        for (const auto &ItemHtml: ListItems)
        {
            FNewsItem Item;
            Item.Platform = Config.Platform;
            Item.CrawlTime = Result.CrawlTime;

            // 应用每个字段规则
            for (const auto &Rule: Config.FieldRules)
            {
                FString Value = ApplyRule(ItemHtml, Rule);

                if (Rule.FieldName == "title")
                {
                    Item.Title = Value;
                } else if (Rule.FieldName == "content")
                {
                    Item.Content = Value;
                } else if (Rule.FieldName == "summary")
                {
                    Item.Summary = Value;
                } else if (Rule.FieldName == "author")
                {
                    Item.Author = Value;
                } else if (Rule.FieldName == "url")
                {
                    Item.Url = Value;
                } else if (Rule.FieldName == "hotValue")
                {
                    try
                    {
                        Item.HotValue = std::stoll(Value);
                    } catch (...)
                    {
                        Item.HotValue = 0;
                    }
                } else if (Rule.FieldName == "publishTime")
                {
                    Item.PublishTime = FContentCleaner::ParseTimeToTimestamp(Value);
                }
            }

            // 验证必需字段
            Item.bIsValid = Item.IsComplete();

            if (Item.bIsValid)
            {
                Item.GenerateId();
            }

            Result.Add(Item);
        }

        return Result;
    }

    FNewsItemList FDefaultParser::ParseJson(const FString &Json, const FParserConfig &Config)
    {
        FNewsItemList Result;
        Result.Platform = Config.Platform;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // TODO: 使用 RapidJSON 实现 JSON 解析
        // 这里提供框架，实际解析需要依赖第三方库

        LNT_LOG_DEBUG("JSON 解析 - 待实现 RapidJSON 集成");

        return Result;
    }

    FNewsItemList FDefaultParser::ParseXml(const FString &Xml, const FParserConfig &Config)
    {
        FNewsItemList Result;
        Result.Platform = Config.Platform;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // TODO: 实现 XML 解析
        LNT_LOG_DEBUG("XML 解析 - 待实现");

        return Result;
    }

    TArray<FString> FDefaultParser::SelectByCss(const FString &Html, const FString &Selector)
    {
        TArray<FString> Results;

        if (Html.empty() || Selector.empty())
        {
            return Results;
        }

        // 简化的 CSS 选择器实现
        // 支持：.class, #id, tag, tag.class

        FString TagName;
        FString ClassName;
        FString IdName;

        // 解析选择器
        if (Selector[0] == '.')
        {
            ClassName = Selector.substr(1);
        } else if (Selector[0] == '#')
        {
            IdName = Selector.substr(1);
        } else
        {
            size_t DotPos = Selector.find('.');
            size_t HashPos = Selector.find('#');

            if (DotPos != FString::npos)
            {
                TagName = Selector.substr(0, DotPos);
                ClassName = Selector.substr(DotPos + 1);
            } else if (HashPos != FString::npos)
            {
                TagName = Selector.substr(0, HashPos);
                IdName = Selector.substr(HashPos + 1);
            } else
            {
                TagName = Selector;
            }
        }

        // 查找匹配的元素
        std::string PatternStr;

        if (!ClassName.empty())
        {
            // 匹配 class 属性
            PatternStr = "<" + (TagName.empty() ? "\\w+" : TagName) +
                         "[^>]*class\\s*=\\s*[\"'][^\"']*\\b" + ClassName +
                         "\\b[^\"']*[\"'][^>]*>([\\s\\S]*?)</" +
                         (TagName.empty() ? "\\w+" : TagName) + ">";
        } else if (!IdName.empty())
        {
            // 匹配 id 属性
            PatternStr = "<" + (TagName.empty() ? "\\w+" : TagName) +
                         "[^>]*id\\s*=\\s*[\"']" + IdName + "[\"'][^>]*>([\\s\\S]*?)</" +
                         (TagName.empty() ? "\\w+" : TagName) + ">";
        } else if (!TagName.empty())
        {
            // 匹配标签名
            PatternStr = "<" + TagName + "[^>]*>([\\s\\S]*?)</" + TagName + ">";
        }

        if (!PatternStr.empty())
        {
            try
            {
                std::regex Pattern(PatternStr, std::regex::icase);
                std::string HtmlStr = Html;
                std::sregex_iterator It(HtmlStr.begin(), HtmlStr.end(), Pattern);
                std::sregex_iterator End;

                while (It != End)
                {
                    Results.push_back((*It)[0].str());
                    ++It;
                }
            } catch (const std::regex_error &E)
            {
                LNT_LOG_ERROR("正则表达式错误: {}", E.what());
            }
        }

        return Results;
    }

    TArray<FString> FDefaultParser::SelectByXPath(const FString &Content, const FString &XPath)
    {
        TArray<FString> Results;

        // TODO: 实现 XPath 选择器
        // 需要 libxml2 或类似库
        LNT_LOG_DEBUG("XPath 选择器 - 待实现");

        return Results;
    }

    TArray<FString> FDefaultParser::SelectByJsonPath(const FString &Json, const FString &JsonPath)
    {
        TArray<FString> Results;

        // TODO: 使用 RapidJSON 实现 JSONPath
        LNT_LOG_DEBUG("JSONPath 选择器 - 待实现");

        return Results;
    }

    TArray<FString> FDefaultParser::SelectByRegex(const FString &Content, const FString &Pattern)
    {
        TArray<FString> Results;

        if (Content.empty() || Pattern.empty())
        {
            return Results;
        }

        try
        {
            std::regex Regex(Pattern);
            std::string ContentStr = Content;
            std::sregex_iterator It(ContentStr.begin(), ContentStr.end(), Regex);
            std::sregex_iterator End;

            while (It != End)
            {
                // 如果有捕获组，返回第一个捕获组；否则返回整个匹配
                if ((*It).size() > 1)
                {
                    Results.push_back((*It)[1].str());
                } else
                {
                    Results.push_back((*It)[0].str());
                }
                ++It;
            }
        } catch (const std::regex_error &E)
        {
            LNT_LOG_ERROR("正则表达式错误: {} - {}", Pattern, E.what());
        }

        return Results;
    }

    FString FDefaultParser::ApplyRule(const FString &Content, const FParserRule &Rule)
    {
        TArray<FString> Matches;

        if (Rule.SelectorType == "CSS")
        {
            Matches = SelectByCss(Content, Rule.Selector);
        } else if (Rule.SelectorType == "XPath")
        {
            Matches = SelectByXPath(Content, Rule.Selector);
        } else if (Rule.SelectorType == "JSONPath")
        {
            Matches = SelectByJsonPath(Content, Rule.Selector);
        } else if (Rule.SelectorType == "Regex")
        {
            Matches = SelectByRegex(Content, Rule.Selector);
        }

        FString Value;

        if (!Matches.empty())
        {
            Value = Matches[0];
        } else if (!Rule.DefaultValue.empty())
        {
            Value = Rule.DefaultValue;
        }

        // 应用后处理
        Value = PostProcess(Value, Rule.PostProcessors);

        return Value;
    }

    FString FDefaultParser::PostProcess(const FString &Value, const TArray<FString> &Processors)
    {
        FString Result = Value;

        for (const auto &Processor: Processors)
        {
            if (Processor == "trim")
            {
                Result = FContentCleaner::TrimWhitespace(Result);
            } else if (Processor == "clean_html")
            {
                Result = FContentCleaner::RemoveHtmlTags(Result);
            } else if (Processor == "decode_entities")
            {
                Result = FContentCleaner::DecodeHtmlEntities(Result);
            } else if (Processor == "clean")
            {
                Result = FContentCleaner::CleanContent(Result);
            } else if (Processor == "extractNumber")
            {
                // 提取数字
                std::regex NumPattern(R"(\d+)");
                std::smatch Match;
                std::string ResultStr = Result;

                if (std::regex_search(ResultStr, Match, NumPattern))
                {
                    Result = Match[0].str();
                }
            } else if (Processor.find("prependBaseUrl:") == 0)
            {
                // 添加基础 URL
                FString BaseUrl = Processor.substr(15);
                if (!Result.empty() && Result[0] == '/')
                {
                    Result = BaseUrl + Result;
                }
            }
        }

        return Result;
    }
} // namespace LetNewsTool
