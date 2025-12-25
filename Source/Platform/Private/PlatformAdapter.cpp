// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Platform/Public/IPlatformAdapter.h"
#include "Platform/Public/SinaPlatformAdapter.h"
#include "Network/Public/HttpClient.h"
#include "Parser/Public/IParser.h"
#include "Core/Public/LogManager.h"

#include <random>
#include <chrono>
#include <fstream>
#include <sstream>
#include <regex>

namespace LetNewsTool
{
    // ============================================================================
    // FPlatformAdapterBase Implementation
    // ============================================================================

    FPlatformAdapterBase::FPlatformAdapterBase(const FPlatformConfig &InConfig)
        : Config(InConfig)
    {
        InitUserAgentPool();
    }

    void FPlatformAdapterBase::InitUserAgentPool()
    {
        UserAgentPool = {
            // Chrome Windows
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/119.0.0.0 Safari/537.36",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/118.0.0.0 Safari/537.36",

            // Chrome macOS
            "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36",
            "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/119.0.0.0 Safari/537.36",

            // Firefox
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:121.0) Gecko/20100101 Firefox/121.0",
            "Mozilla/5.0 (Macintosh; Intel Mac OS X 10.15; rv:121.0) Gecko/20100101 Firefox/121.0",

            // Safari
            "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.2 Safari/605.1.15",

            // Edge
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36 Edg/120.0.0.0"
        };
    }

    FString FPlatformAdapterBase::GetRandomUserAgent() const
    {
        if (UserAgentPool.empty())
        {
            return "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36";
        }

        static std::random_device RD;
        static std::mt19937 Gen(RD());
        std::uniform_int_distribution<size_t> Dist(0, UserAgentPool.size() - 1);

        return UserAgentPool[Dist(Gen)];
    }

    TArray<std::pair<FString, FString> > FPlatformAdapterBase::GetRequestHeaders() const
    {
        TArray<std::pair<FString, FString> > Headers;

        // 添加基础请求头
        Headers.emplace_back("User-Agent", GetRandomUserAgent());
        Headers.emplace_back("Accept", "text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8");
        Headers.emplace_back("Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8");
        Headers.emplace_back("Accept-Encoding", "gzip, deflate");
        Headers.emplace_back("Connection", "keep-alive");
        Headers.emplace_back("Cache-Control", "no-cache");

        // 添加平台特定请求头
        for (const auto &Header: Config.CustomHeaders)
        {
            Headers.push_back(Header);
        }

        return Headers;
    }

    bool FPlatformAdapterBase::CheckRobotsTxt() const
    {
        // TODO: Implement robots.txt checking
        return true;
    }

    // ============================================================================
    // FSinaPlatformAdapter Implementation
    // ============================================================================

    FSinaPlatformAdapter::FSinaPlatformAdapter()
        : FPlatformAdapterBase(FPlatformConfig())
    {
        InitDefaultConfig();
    }

    FSinaPlatformAdapter::FSinaPlatformAdapter(const FPlatformConfig &InConfig)
        : FPlatformAdapterBase(InConfig)
    {
        if (Config.HotListUrl.empty())
        {
            InitDefaultConfig();
        }
    }

    void FSinaPlatformAdapter::InitDefaultConfig()
    {
        Config.Type = EPlatformType::Sina;
        Config.Name = "sina";
        Config.DisplayName = "Sina News";
        Config.HotListUrl = "https://news.sina.com.cn/hotnews/";
        Config.ResponseFormat = "HTML";
        Config.bEnabled = true;
    }

    FNewsItemList FSinaPlatformAdapter::FetchHotList()
    {
        LNT_LOG_INFO("Fetching Sina News...");

        FNewsItemList Result;
        Result.Platform = EPlatformType::Sina;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        FHttpRequest Request;
        Request.Url = Config.HotListUrl;
        Request.Method = EHttpMethod::Get;
        Request.Headers = GetRequestHeaders();
        Request.TimeoutSec = 30;

        FHttpClientCurl HttpClient;
        HttpClient.Initialize();

        FHttpResponse Response = HttpClient.Execute(Request);

        if (!Response.bSuccess)
        {
            SetLastError("HTTP request failed: " + Response.ErrorMessage);
            LNT_LOG_ERROR("Sina News fetch failed: {}", Response.ErrorMessage);
            return Result;
        }

        if (!Response.IsSuccessStatusCode())
        {
            SetLastError("HTTP status error: " + std::to_string(Response.StatusCode));
            LNT_LOG_ERROR("Sina News returned error status: {}", Response.StatusCode);
            return Result;
        }

        Result = ParseHotListResponse(Response.Body);

        LNT_LOG_INFO("Sina News fetch complete, got {} items", Result.Items.size());

        return Result;
    }

    TOptional<FNewsItem> FSinaPlatformAdapter::FetchDetail(const FString &Url)
    {
        LNT_LOG_DEBUG("Fetching Sina News detail: {}", Url);

        FHttpRequest Request;
        Request.Url = Url;
        Request.Method = EHttpMethod::Get;
        Request.Headers = GetRequestHeaders();
        Request.TimeoutSec = 30;

        FHttpClientCurl HttpClient;
        HttpClient.Initialize();

        FHttpResponse Response = HttpClient.Execute(Request);

        if (!Response.bSuccess || !Response.IsSuccessStatusCode())
        {
            return std::nullopt;
        }

        return ParseDetailResponse(Response.Body);
    }

    void FSinaPlatformAdapter::FetchHotListAsync(TFunction<void(FNewsItemList)> Callback)
    {
        FHttpRequest Request;
        Request.Url = Config.HotListUrl;
        Request.Method = EHttpMethod::Get;
        Request.Headers = GetRequestHeaders();
        Request.TimeoutSec = 30;

        FAsyncHttpManager::Get().SubmitRequest(Request,
                                               [this, Callback = std::move(Callback)](const FHttpResponse &Response)
                                               {
                                                   FNewsItemList Result;
                                                   Result.Platform = EPlatformType::Sina;

                                                   if (Response.bSuccess && Response.IsSuccessStatusCode())
                                                   {
                                                       Result = ParseHotListResponse(Response.Body);
                                                   }

                                                   if (Callback)
                                                   {
                                                       Callback(Result);
                                                   }
                                               });
    }

    FNewsItemList FSinaPlatformAdapter::ParseHotListResponse(const FString &ResponseBody)
    {
        return ParseHotListHtml(ResponseBody);
    }

    TOptional<FNewsItem> FSinaPlatformAdapter::ParseDetailResponse(const FString &ResponseBody)
    {
        return ParseDetailHtml(ResponseBody);
    }

    FNewsItemList FSinaPlatformAdapter::ParseHotListHtml(const FString &Html)
    {
        FNewsItemList Result;
        Result.Platform = EPlatformType::Sina;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        if (Html.empty())
        {
            return Result;
        }

        // Simple link extraction without complex regex
        // Look for <a href="...sina...">title</a> patterns
        std::string HtmlStr = Html;
        size_t pos = 0;
        int32 Rank = 1;

        while (pos < HtmlStr.length() && Result.Items.size() < 50)
        {
            // Find <a tag
            size_t aStart = HtmlStr.find("<a ", pos);
            if (aStart == std::string::npos)
            {
                aStart = HtmlStr.find("<a\t", pos);
            }
            if (aStart == std::string::npos)
            {
                break;
            }

            // Find href attribute
            size_t hrefPos = HtmlStr.find("href=\"", aStart);
            if (hrefPos == std::string::npos || hrefPos > aStart + 200)
            {
                pos = aStart + 1;
                continue;
            }

            size_t urlStart = hrefPos + 6;
            size_t urlEnd = HtmlStr.find("\"", urlStart);
            if (urlEnd == std::string::npos)
            {
                pos = aStart + 1;
                continue;
            }

            std::string url = HtmlStr.substr(urlStart, urlEnd - urlStart);

            // Check if it's a sina URL
            if (url.find("sina") == std::string::npos)
            {
                pos = urlEnd + 1;
                continue;
            }

            // Find closing > of <a> tag
            size_t tagEnd = HtmlStr.find(">", urlEnd);
            if (tagEnd == std::string::npos)
            {
                pos = urlEnd + 1;
                continue;
            }

            // Find </a>
            size_t aEnd = HtmlStr.find("</a>", tagEnd);
            if (aEnd == std::string::npos)
            {
                pos = tagEnd + 1;
                continue;
            }

            // Extract title
            std::string title = HtmlStr.substr(tagEnd + 1, aEnd - tagEnd - 1);
            title = FContentCleaner::RemoveHtmlTags(title);
            title = FContentCleaner::TrimWhitespace(title);

            if (!title.empty() && title.length() > 5)
            {
                FNewsItem Item;
                Item.Platform = EPlatformType::Sina;
                Item.PlatformName = "Sina News";
                Item.Url = url;
                Item.Title = title;
                Item.CrawlTime = Result.CrawlTime;
                Item.Rank = Rank++;
                Item.bIsValid = true;
                Item.GenerateId();
                Result.Add(Item);
            }

            pos = aEnd + 4;
        }

        Result.RemoveDuplicates();
        return Result;
    }

    TOptional<FNewsItem> FSinaPlatformAdapter::ParseDetailHtml(const FString &Html)
    {
        if (Html.empty())
        {
            return std::nullopt;
        }

        FNewsItem Item;
        Item.Platform = EPlatformType::Sina;
        Item.PlatformName = "Sina News";
        Item.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // Simple extraction of title from <h1> tag
        std::string HtmlStr = Html;
        size_t h1Start = HtmlStr.find("<h1");
        if (h1Start != std::string::npos)
        {
            size_t h1TagEnd = HtmlStr.find(">", h1Start);
            size_t h1End = HtmlStr.find("</h1>", h1TagEnd);
            if (h1TagEnd != std::string::npos && h1End != std::string::npos)
            {
                Item.Title = FContentCleaner::CleanContent(HtmlStr.substr(h1TagEnd + 1, h1End - h1TagEnd - 1));
            }
        }

        Item.bIsValid = !Item.Title.empty();
        if (Item.bIsValid)
        {
            Item.GenerateId();
        }

        return Item;
    }

    int64 FSinaPlatformAdapter::ExtractHotValue(const FString &HotText)
    {
        // Simple number extraction
        std::string TextStr = HotText;
        std::string NumStr;
        for (char c: TextStr)
        {
            if (std::isdigit(c) || c == '.')
            {
                NumStr += c;
            } else if (!NumStr.empty())
            {
                break;
            }
        }

        if (!NumStr.empty())
        {
            try
            {
                return static_cast<int64>(std::stod(NumStr));
            } catch (...)
            {
                return 0;
            }
        }

        return 0;
    }

    int64 FSinaPlatformAdapter::ParsePublishTime(const FString &TimeText)
    {
        return FContentCleaner::ParseTimeToTimestamp(TimeText);
    }

    // ============================================================================
    // FTencentPlatformAdapter Implementation
    // ============================================================================

    FTencentPlatformAdapter::FTencentPlatformAdapter()
        : FPlatformAdapterBase(FPlatformConfig())
    {
        InitDefaultConfig();
    }

    FTencentPlatformAdapter::FTencentPlatformAdapter(const FPlatformConfig &InConfig)
        : FPlatformAdapterBase(InConfig)
    {
        if (Config.HotListUrl.empty())
        {
            InitDefaultConfig();
        }
    }

    void FTencentPlatformAdapter::InitDefaultConfig()
    {
        Config.Type = EPlatformType::Tencent;
        Config.Name = "tencent";
        Config.DisplayName = "Tencent News";
        Config.HotListUrl = "https://news.qq.com/";
        Config.ResponseFormat = "HTML";
        Config.bEnabled = true;
    }

    FNewsItemList FTencentPlatformAdapter::FetchHotList()
    {
        LNT_LOG_INFO("Fetching Tencent News...");

        FNewsItemList Result;
        Result.Platform = EPlatformType::Tencent;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        FHttpRequest Request;
        Request.Url = Config.HotListUrl;
        Request.Headers = GetRequestHeaders();

        FHttpClientCurl HttpClient;
        HttpClient.Initialize();

        FHttpResponse Response = HttpClient.Execute(Request);

        if (Response.bSuccess && Response.IsSuccessStatusCode())
        {
            Result = ParseHotListResponse(Response.Body);
        } else
        {
            SetLastError("Tencent News request failed");
        }

        LNT_LOG_INFO("Tencent News fetch complete, got {} items", Result.Items.size());

        return Result;
    }

    TOptional<FNewsItem> FTencentPlatformAdapter::FetchDetail(const FString &Url)
    {
        return std::nullopt;
    }

    void FTencentPlatformAdapter::FetchHotListAsync(TFunction<void(FNewsItemList)> Callback)
    {
        FHttpRequest Request;
        Request.Url = Config.HotListUrl;
        Request.Headers = GetRequestHeaders();

        FAsyncHttpManager::Get().SubmitRequest(Request,
                                               [this, Callback](const FHttpResponse &Response)
                                               {
                                                   FNewsItemList Result;
                                                   if (Response.bSuccess)
                                                   {
                                                       Result = ParseHotListResponse(Response.Body);
                                                   }
                                                   if (Callback) Callback(Result);
                                               });
    }

    FNewsItemList FTencentPlatformAdapter::ParseHotListResponse(const FString &ResponseBody)
    {
        FNewsItemList Result;
        Result.Platform = EPlatformType::Tencent;
        Result.CrawlTime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // Simple link extraction for qq.com
        std::string HtmlStr = ResponseBody;
        size_t pos = 0;
        int32 Rank = 1;

        while (pos < HtmlStr.length() && Result.Items.size() < 50)
        {
            size_t hrefPos = HtmlStr.find("href=\"", pos);
            if (hrefPos == std::string::npos)
            {
                break;
            }

            size_t urlStart = hrefPos + 6;
            size_t urlEnd = HtmlStr.find("\"", urlStart);
            if (urlEnd == std::string::npos)
            {
                pos = hrefPos + 1;
                continue;
            }

            std::string url = HtmlStr.substr(urlStart, urlEnd - urlStart);

            if (url.find("qq.com") == std::string::npos)
            {
                pos = urlEnd + 1;
                continue;
            }

            size_t tagEnd = HtmlStr.find(">", urlEnd);
            if (tagEnd == std::string::npos)
            {
                pos = urlEnd + 1;
                continue;
            }

            size_t aEnd = HtmlStr.find("</a>", tagEnd);
            if (aEnd == std::string::npos)
            {
                pos = tagEnd + 1;
                continue;
            }

            std::string title = HtmlStr.substr(tagEnd + 1, aEnd - tagEnd - 1);
            title = FContentCleaner::RemoveHtmlTags(title);
            title = FContentCleaner::TrimWhitespace(title);

            if (!title.empty() && title.length() > 5)
            {
                FNewsItem Item;
                Item.Platform = EPlatformType::Tencent;
                Item.PlatformName = "Tencent News";
                Item.Url = url;
                Item.Title = title;
                Item.CrawlTime = Result.CrawlTime;
                Item.Rank = Rank++;
                Item.bIsValid = true;
                Item.GenerateId();
                Result.Add(Item);
            }

            pos = aEnd + 4;
        }

        Result.RemoveDuplicates();
        return Result;
    }

    TOptional<FNewsItem> FTencentPlatformAdapter::ParseDetailResponse(const FString &ResponseBody)
    {
        return std::nullopt;
    }

    // ============================================================================
    // Other Platform Adapters (Simplified)
    // ============================================================================

    // NetEase
    FNetEasePlatformAdapter::FNetEasePlatformAdapter()
        : FPlatformAdapterBase(FPlatformConfig())
    {
        InitDefaultConfig();
    }

    FNetEasePlatformAdapter::FNetEasePlatformAdapter(const FPlatformConfig &InConfig)
        : FPlatformAdapterBase(InConfig)
    {
        if (Config.HotListUrl.empty()) InitDefaultConfig();
    }

    void FNetEasePlatformAdapter::InitDefaultConfig()
    {
        Config.Type = EPlatformType::NetEase;
        Config.Name = "netease";
        Config.DisplayName = "NetEase News";
        Config.HotListUrl = "https://news.163.com/";
        Config.ResponseFormat = "HTML";
        Config.bEnabled = true;
    }

    FNewsItemList FNetEasePlatformAdapter::FetchHotList()
    {
        LNT_LOG_INFO("Fetching NetEase News...");
        FNewsItemList Result;
        Result.Platform = EPlatformType::NetEase;
        return Result;
    }

    TOptional<FNewsItem> FNetEasePlatformAdapter::FetchDetail(const FString &Url) { return std::nullopt; }

    void FNetEasePlatformAdapter::FetchHotListAsync(TFunction<void(FNewsItemList)> Callback)
    {
        if (Callback) Callback(FetchHotList());
    }

    FNewsItemList FNetEasePlatformAdapter::ParseHotListResponse(const FString &ResponseBody) { return FNewsItemList(); }

    TOptional<FNewsItem> FNetEasePlatformAdapter::ParseDetailResponse(const FString &ResponseBody)
    {
        return std::nullopt;
    }

    // Toutiao
    FToutiaoPlatformAdapter::FToutiaoPlatformAdapter()
        : FPlatformAdapterBase(FPlatformConfig())
    {
        InitDefaultConfig();
    }

    FToutiaoPlatformAdapter::FToutiaoPlatformAdapter(const FPlatformConfig &InConfig)
        : FPlatformAdapterBase(InConfig)
    {
        if (Config.HotListUrl.empty()) InitDefaultConfig();
    }

    void FToutiaoPlatformAdapter::InitDefaultConfig()
    {
        Config.Type = EPlatformType::Toutiao;
        Config.Name = "toutiao";
        Config.DisplayName = "Toutiao";
        Config.HotListUrl = "https://www.toutiao.com/hot-event/hot-board/?origin=toutiao_pc";
        Config.ResponseFormat = "JSON";
        Config.bEnabled = true;
        Config.CustomHeaders.emplace_back("Referer", "https://www.toutiao.com/");
    }

    FNewsItemList FToutiaoPlatformAdapter::FetchHotList()
    {
        LNT_LOG_INFO("Fetching Toutiao...");
        FNewsItemList Result;
        Result.Platform = EPlatformType::Toutiao;
        return Result;
    }

    TOptional<FNewsItem> FToutiaoPlatformAdapter::FetchDetail(const FString &Url) { return std::nullopt; }

    void FToutiaoPlatformAdapter::FetchHotListAsync(TFunction<void(FNewsItemList)> Callback)
    {
        if (Callback) Callback(FetchHotList());
    }

    FNewsItemList FToutiaoPlatformAdapter::ParseHotListResponse(const FString &ResponseBody)
    {
        return ParseHotListJson(ResponseBody);
    }

    TOptional<FNewsItem> FToutiaoPlatformAdapter::ParseDetailResponse(const FString &ResponseBody)
    {
        return std::nullopt;
    }

    FNewsItemList FToutiaoPlatformAdapter::ParseHotListJson(const FString &Json)
    {
        // TODO: Use RapidJSON for parsing
        return FNewsItemList();
    }

    // ThePaper
    FThePaperPlatformAdapter::FThePaperPlatformAdapter()
        : FPlatformAdapterBase(FPlatformConfig())
    {
        InitDefaultConfig();
    }

    FThePaperPlatformAdapter::FThePaperPlatformAdapter(const FPlatformConfig &InConfig)
        : FPlatformAdapterBase(InConfig)
    {
        if (Config.HotListUrl.empty()) InitDefaultConfig();
    }

    void FThePaperPlatformAdapter::InitDefaultConfig()
    {
        Config.Type = EPlatformType::ThePaper;
        Config.Name = "thepaper";
        Config.DisplayName = "ThePaper";
        Config.HotListUrl = "https://www.thepaper.cn/";
        Config.ResponseFormat = "HTML";
        Config.bEnabled = true;
    }

    FNewsItemList FThePaperPlatformAdapter::FetchHotList()
    {
        LNT_LOG_INFO("Fetching ThePaper...");
        FNewsItemList Result;
        Result.Platform = EPlatformType::ThePaper;
        return Result;
    }

    TOptional<FNewsItem> FThePaperPlatformAdapter::FetchDetail(const FString &Url) { return std::nullopt; }

    void FThePaperPlatformAdapter::FetchHotListAsync(TFunction<void(FNewsItemList)> Callback)
    {
        if (Callback) Callback(FetchHotList());
    }

    FNewsItemList FThePaperPlatformAdapter::ParseHotListResponse(const FString &ResponseBody)
    {
        return FNewsItemList();
    }

    TOptional<FNewsItem> FThePaperPlatformAdapter::ParseDetailResponse(const FString &ResponseBody)
    {
        return std::nullopt;
    }

    // ============================================================================
    // FPlatformAdapterFactory Implementation
    // ============================================================================

    TSharedPtr<IPlatformAdapter> FPlatformAdapterFactory::Create(EPlatformType Type)
    {
        switch (Type)
        {
            case EPlatformType::Sina:
                return std::make_shared<FSinaPlatformAdapter>();
            case EPlatformType::Tencent:
                return std::make_shared<FTencentPlatformAdapter>();
            case EPlatformType::NetEase:
                return std::make_shared<FNetEasePlatformAdapter>();
            case EPlatformType::Toutiao:
                return std::make_shared<FToutiaoPlatformAdapter>();
            case EPlatformType::ThePaper:
                return std::make_shared<FThePaperPlatformAdapter>();
            default:
                return nullptr;
        }
    }

    TSharedPtr<IPlatformAdapter> FPlatformAdapterFactory::CreateFromConfig(const FPlatformConfig &Config)
    {
        switch (Config.Type)
        {
            case EPlatformType::Sina:
                return std::make_shared<FSinaPlatformAdapter>(Config);
            case EPlatformType::Tencent:
                return std::make_shared<FTencentPlatformAdapter>(Config);
            case EPlatformType::NetEase:
                return std::make_shared<FNetEasePlatformAdapter>(Config);
            case EPlatformType::Toutiao:
                return std::make_shared<FToutiaoPlatformAdapter>(Config);
            case EPlatformType::ThePaper:
                return std::make_shared<FThePaperPlatformAdapter>(Config);
            default:
                return nullptr;
        }
    }

    TArray<TSharedPtr<IPlatformAdapter> > FPlatformAdapterFactory::CreateAllFromConfig(const FString &ConfigPath)
    {
        TArray<TSharedPtr<IPlatformAdapter> > Adapters;

        // TODO: Load platform configs from file and create adapters
        // Here we create default adapters for all platforms

        Adapters.push_back(Create(EPlatformType::Sina));
        Adapters.push_back(Create(EPlatformType::Tencent));
        Adapters.push_back(Create(EPlatformType::NetEase));
        Adapters.push_back(Create(EPlatformType::Toutiao));
        Adapters.push_back(Create(EPlatformType::ThePaper));

        return Adapters;
    }
} // namespace LetNewsTool
