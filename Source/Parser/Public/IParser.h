// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"
#include "Core/Public/NewsItem.h"

namespace LetNewsTool
{
    /**
 * FParserRule - 解析规则
 */
    struct LNT_API FParserRule
    {
        /** 规则名称 */
        FString Name;

        /** 字段名 */
        FString FieldName;

        /** 选择器类型（XPath/CSS/JSONPath/Regex） */
        FString SelectorType = "CSS";

        /** 选择器表达式 */
        FString Selector;

        /** 是否必需 */
        bool bRequired = false;

        /** 默认值 */
        FString DefaultValue;

        /** 后处理（trim/clean_html/to_timestamp等） */
        TArray<FString> PostProcessors;
    };

    /**
 * FParserConfig - 解析配置
 */
    struct LNT_API FParserConfig
    {
        /** 平台类型 */
        EPlatformType Platform = EPlatformType::Unknown;

        /** 响应格式 */
        FString ResponseFormat = "HTML";

        /** 编码 */
        FString Encoding = "UTF-8";

        /** 列表项选择器 */
        FString ListItemSelector;

        /** 字段解析规则 */
        TArray<FParserRule> FieldRules;

        /** 从JSON文件加载 */
        static TOptional<FParserConfig> LoadFromFile(const FString &FilePath);
    };

    /**
 * IParser - 解析器接口
 */
    class LNT_API IParser
    {
    public:
        virtual ~IParser() = default;

        /**
     * 解析HTML内容
     * @param Html HTML内容
     * @param Config 解析配置
     * @return 解析后的新闻列表
     */
        virtual FNewsItemList ParseHtml(const FString &Html, const FParserConfig &Config) = 0;

        /**
     * 解析JSON内容
     * @param Json JSON内容
     * @param Config 解析配置
     * @return 解析后的新闻列表
     */
        virtual FNewsItemList ParseJson(const FString &Json, const FParserConfig &Config) = 0;

        /**
     * 解析XML内容
     * @param Xml XML内容
     * @param Config 解析配置
     * @return 解析后的新闻列表
     */
        virtual FNewsItemList ParseXml(const FString &Xml, const FParserConfig &Config) = 0;

        /**
     * 使用CSS选择器提取内容
     * @param Html HTML内容
     * @param Selector CSS选择器
     * @return 匹配的内容列表
     */
        virtual TArray<FString> SelectByCss(const FString &Html, const FString &Selector) = 0;

        /**
     * 使用XPath提取内容
     * @param Content HTML/XML内容
     * @param XPath XPath表达式
     * @return 匹配的内容列表
     */
        virtual TArray<FString> SelectByXPath(const FString &Content, const FString &XPath) = 0;

        /**
     * 使用JSONPath提取内容
     * @param Json JSON内容
     * @param JsonPath JSONPath表达式
     * @return 匹配的内容列表
     */
        virtual TArray<FString> SelectByJsonPath(const FString &Json, const FString &JsonPath) = 0;

        /**
     * 使用正则表达式提取内容
     * @param Content 内容
     * @param Pattern 正则表达式
     * @return 匹配的内容列表
     */
        virtual TArray<FString> SelectByRegex(const FString &Content, const FString &Pattern) = 0;
    };

    /**
 * FContentCleaner - 内容清洗器
 */
    class LNT_API FContentCleaner
    {
    public:
        /**
     * 清洗HTML标签
     * @param Content 原始内容
     * @return 清洗后的内容
     */
        static FString RemoveHtmlTags(const FString &Content);

        /**
     * 清洗空白字符
     * @param Content 原始内容
     * @return 清洗后的内容
     */
        static FString TrimWhitespace(const FString &Content);

        /**
     * 清洗特殊字符
     * @param Content 原始内容
     * @return 清洗后的内容
     */
        static FString RemoveSpecialChars(const FString &Content);

        /**
     * 统一换行符
     * @param Content 原始内容
     * @return 处理后的内容
     */
        static FString NormalizeLineBreaks(const FString &Content);

        /**
     * 解码HTML实体
     * @param Content 原始内容
     * @return 解码后的内容
     */
        static FString DecodeHtmlEntities(const FString &Content);

        /**
     * 完整清洗流程
     * @param Content 原始内容
     * @return 清洗后的内容
     */
        static FString CleanContent(const FString &Content);

        /**
     * 解析时间字符串为UTC时间戳
     * @param TimeStr 时间字符串
     * @param Format 时间格式
     * @return UTC时间戳
     */
        static int64 ParseTimeToTimestamp(const FString &TimeStr, const FString &Format = "");
    };

    /**
 * FDefaultParser - 默认解析器实现
 */
    class LNT_API FDefaultParser : public IParser
    {
    public:
        virtual FNewsItemList ParseHtml(const FString &Html, const FParserConfig &Config) override;

        virtual FNewsItemList ParseJson(const FString &Json, const FParserConfig &Config) override;

        virtual FNewsItemList ParseXml(const FString &Xml, const FParserConfig &Config) override;

        virtual TArray<FString> SelectByCss(const FString &Html, const FString &Selector) override;

        virtual TArray<FString> SelectByXPath(const FString &Content, const FString &XPath) override;

        virtual TArray<FString> SelectByJsonPath(const FString &Json, const FString &JsonPath) override;

        virtual TArray<FString> SelectByRegex(const FString &Content, const FString &Pattern) override;

    private:
        /** 应用字段规则 */
        FString ApplyRule(const FString &Content, const FParserRule &Rule);

        /** 执行后处理 */
        FString PostProcess(const FString &Value, const TArray<FString> &Processors);
    };
} // namespace LetNewsTool