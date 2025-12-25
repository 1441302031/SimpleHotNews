// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Storage/Public/IStorageProvider.h"
#include "Core/Public/LogManager.h"

#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <algorithm>

namespace LetNewsTool
{
    // ============================================================================
    // FJsonStorageProvider 实现
    // ============================================================================

    FJsonStorageProvider::~FJsonStorageProvider()
    {
        Shutdown();
    }

    bool FJsonStorageProvider::Initialize(const FStorageConfig &InConfig)
    {
        Config = InConfig;

        // 创建存储目录
        if (!std::filesystem::exists(Config.Path))
        {
            std::filesystem::create_directories(Config.Path);
        }

        bInitialized = true;

        LNT_LOG_INFO("JSON 存储初始化完成，路径: {}", Config.Path);

        return true;
    }

    void FJsonStorageProvider::Shutdown()
    {
        if (!bInitialized)
        {
            return;
        }

        // 刷新缓冲区
        Flush();

        bInitialized = false;

        LNT_LOG_INFO("JSON 存储已关闭");
    }

    bool FJsonStorageProvider::Save(const FNewsItem &Item)
    {
        if (!bInitialized)
        {
            return false;
        }

        if (Config.bBatchWrite)
        {
            // 批量写入模式：添加到缓冲区
            WriteBuffer.push_back(Item);

            if (static_cast<int32>(WriteBuffer.size()) >= Config.BatchSize)
            {
                Flush();
            }

            return true;
        } else
        {
            // 立即写入模式
            TArray<FNewsItem> Items = {Item};
            return SaveBatch(Items) > 0;
        }
    }

    int32 FJsonStorageProvider::SaveBatch(const TArray<FNewsItem> &Items)
    {
        if (!bInitialized || Items.empty())
        {
            return 0;
        }

        FString FilePath = GetCurrentFilePath();

        // 检查是否需要轮转
        if (ShouldRotate())
        {
            RotateFile();
            FilePath = GetCurrentFilePath();
        }

        // 打开文件（追加模式）
        std::ofstream File(FilePath, std::ios::app);
        if (!File.is_open())
        {
            LNT_LOG_ERROR("无法打开存储文件: {}", FilePath);
            return 0;
        }

        int32 SavedCount = 0;

        for (const auto &Item: Items)
        {
            // 写入 JSON 行（JSON Lines 格式）
            File << Item.ToJson() << "\n";
            ++SavedCount;
        }

        File.close();

        LNT_LOG_DEBUG("保存 {} 条新闻到: {}", SavedCount, FilePath);

        return SavedCount;
    }

    bool FJsonStorageProvider::Update(const FNewsItem &Item)
    {
        // JSON Lines 格式不支持原地更新
        // 实际更新需要重写整个文件或使用数据库
        LNT_LOG_WARNING("JSON 存储不支持更新操作");
        return false;
    }

    bool FJsonStorageProvider::Delete(const FString &Id)
    {
        // JSON Lines 格式不支持删除
        LNT_LOG_WARNING("JSON 存储不支持删除操作");
        return false;
    }

    TOptional<FNewsItem> FJsonStorageProvider::GetById(const FString &Id)
    {
        if (!bInitialized || Id.empty())
        {
            return std::nullopt;
        }

        // 遍历所有文件查找
        for (const auto &Entry: std::filesystem::directory_iterator(Config.Path))
        {
            if (!Entry.is_regular_file() || Entry.path().extension() != ".json")
            {
                continue;
            }

            std::ifstream File(Entry.path());
            std::string Line;

            while (std::getline(File, Line))
            {
                // 简单检查 ID
                if (Line.find("\"id\": \"" + Id + "\"") != std::string::npos ||
                    Line.find("\"id\":\"" + Id + "\"") != std::string::npos)
                {
                    auto Item = FNewsItem::FromJson(Line);
                    if (Item.has_value())
                    {
                        return Item;
                    }
                }
            }
        }

        return std::nullopt;
    }

    TOptional<FNewsItem> FJsonStorageProvider::GetByUrl(const FString &Url)
    {
        if (!bInitialized || Url.empty())
        {
            return std::nullopt;
        }

        // 遍历所有文件查找
        for (const auto &Entry: std::filesystem::directory_iterator(Config.Path))
        {
            if (!Entry.is_regular_file() || Entry.path().extension() != ".json")
            {
                continue;
            }

            std::ifstream File(Entry.path());
            std::string Line;

            while (std::getline(File, Line))
            {
                if (Line.find(Url) != std::string::npos)
                {
                    auto Item = FNewsItem::FromJson(Line);
                    if (Item.has_value())
                    {
                        return Item;
                    }
                }
            }
        }

        return std::nullopt;
    }

    TArray<FNewsItem> FJsonStorageProvider::Query(const FQueryFilter &Filter)
    {
        TArray<FNewsItem> Results;

        if (!bInitialized)
        {
            return Results;
        }

        // 遍历所有文件
        for (const auto &Entry: std::filesystem::directory_iterator(Config.Path))
        {
            if (!Entry.is_regular_file() || Entry.path().extension() != ".json")
            {
                continue;
            }

            std::ifstream File(Entry.path());
            std::string Line;

            while (std::getline(File, Line))
            {
                auto Item = FNewsItem::FromJson(Line);
                if (!Item.has_value())
                {
                    continue;
                }

                // 应用过滤条件
                bool bMatch = true;

                if (Filter.Platform.has_value() && Item->Platform != Filter.Platform.value())
                {
                    bMatch = false;
                }

                if (Filter.StartTime.has_value() && Item->CrawlTime < Filter.StartTime.value())
                {
                    bMatch = false;
                }

                if (Filter.EndTime.has_value() && Item->CrawlTime > Filter.EndTime.value())
                {
                    bMatch = false;
                }

                if (Filter.MinHotValue.has_value() && Item->HotValue < Filter.MinHotValue.value())
                {
                    bMatch = false;
                }

                if (Filter.Keyword.has_value())
                {
                    const FString &Keyword = Filter.Keyword.value();
                    if (Item->Title.find(Keyword) == FString::npos &&
                        Item->Content.find(Keyword) == FString::npos)
                    {
                        bMatch = false;
                    }
                }

                if (bMatch)
                {
                    Results.push_back(std::move(Item.value()));
                }
            }
        }

        // 排序
        if (Filter.OrderBy == "CrawlTime")
        {
            std::sort(Results.begin(), Results.end(),
                      [&Filter](const FNewsItem &A, const FNewsItem &B)
                      {
                          return Filter.bDescending ? (A.CrawlTime > B.CrawlTime) : (A.CrawlTime < B.CrawlTime);
                      });
        } else if (Filter.OrderBy == "HotValue")
        {
            std::sort(Results.begin(), Results.end(),
                      [&Filter](const FNewsItem &A, const FNewsItem &B)
                      {
                          return Filter.bDescending ? (A.HotValue > B.HotValue) : (A.HotValue < B.HotValue);
                      });
        }

        // 分页
        int32 Start = Filter.Offset;
        int32 End = std::min(Filter.Offset + Filter.Limit, static_cast<int32>(Results.size()));

        if (Start >= static_cast<int32>(Results.size()))
        {
            return {};
        }

        return TArray<FNewsItem>(Results.begin() + Start, Results.begin() + End);
    }

    int64 FJsonStorageProvider::Count(const FQueryFilter &Filter)
    {
        // 简单实现：查询后计数
        auto Results = Query(FQueryFilter{
            Filter.Platform,
            Filter.StartTime,
            Filter.EndTime,
            Filter.MinHotValue,
            Filter.Keyword,
            "CrawlTime",
            true,
            0,
            INT32_MAX
        });

        return static_cast<int64>(Results.size());
    }

    bool FJsonStorageProvider::Exists(const FString &Id)
    {
        return GetById(Id).has_value();
    }

    TArray<FString> FJsonStorageProvider::ExistsBatch(const TArray<FString> &Ids)
    {
        TArray<FString> ExistingIds;

        for (const auto &Id: Ids)
        {
            if (Exists(Id))
            {
                ExistingIds.push_back(Id);
            }
        }

        return ExistingIds;
    }

    bool FJsonStorageProvider::ExportToJson(const FQueryFilter &Filter, const FString &FilePath)
    {
        auto Results = Query(Filter);

        std::ofstream File(FilePath);
        if (!File.is_open())
        {
            return false;
        }

        File << "[\n";

        for (size_t i = 0; i < Results.size(); ++i)
        {
            File << Results[i].ToJson();

            if (i < Results.size() - 1)
            {
                File << ",";
            }

            File << "\n";
        }

        File << "]\n";
        File.close();

        LNT_LOG_INFO("导出 {} 条新闻到: {}", Results.size(), FilePath);

        return true;
    }

    bool FJsonStorageProvider::ExportToCsv(const FQueryFilter &Filter, const FString &FilePath)
    {
        auto Results = Query(Filter);

        std::ofstream File(FilePath);
        if (!File.is_open())
        {
            return false;
        }

        // 写入 UTF-8 BOM（Excel 兼容）
        File << "\xEF\xBB\xBF";

        // 写入表头
        File << "ID,平台,标题,作者,URL,发布时间,抓取时间,热度,阅读量,点赞数,评论数,排名\n";

        // 写入数据
        for (const auto &Item: Results)
        {
            // CSV 转义：双引号内的内容需要将双引号替换为两个双引号
            auto EscapeCsv = [](const FString &Str) -> FString
            {
                FString Result = Str;
                size_t Pos = 0;
                while ((Pos = Result.find("\"", Pos)) != FString::npos)
                {
                    Result.replace(Pos, 1, "\"\"");
                    Pos += 2;
                }
                return "\"" + Result + "\"";
            };

            File << EscapeCsv(Item.Id) << ","
                    << static_cast<int>(Item.Platform) << ","
                    << EscapeCsv(Item.Title) << ","
                    << EscapeCsv(Item.Author) << ","
                    << EscapeCsv(Item.Url) << ","
                    << Item.PublishTime << ","
                    << Item.CrawlTime << ","
                    << Item.HotValue << ","
                    << Item.ReadCount << ","
                    << Item.LikeCount << ","
                    << Item.CommentCount << ","
                    << Item.Rank << "\n";
        }

        File.close();

        LNT_LOG_INFO("导出 {} 条新闻到 CSV: {}", Results.size(), FilePath);

        return true;
    }

    void FJsonStorageProvider::Flush()
    {
        if (WriteBuffer.empty())
        {
            return;
        }

        SaveBatch(WriteBuffer);
        WriteBuffer.clear();
    }

    int32 FJsonStorageProvider::CleanupExpired(int64 BeforeTime)
    {
        int32 DeletedCount = 0;

        // 遍历所有文件
        for (const auto &Entry: std::filesystem::directory_iterator(Config.Path))
        {
            if (!Entry.is_regular_file() || Entry.path().extension() != ".json")
            {
                continue;
            }

            // 检查文件修改时间
            auto FileTime = std::filesystem::last_write_time(Entry.path());
            auto SystemTime = std::chrono::clock_cast<std::chrono::system_clock>(FileTime);
            auto Timestamp = std::chrono::duration_cast<std::chrono::seconds>(
                SystemTime.time_since_epoch()).count();

            if (Timestamp < BeforeTime)
            {
                std::filesystem::remove(Entry.path());
                ++DeletedCount;

                LNT_LOG_DEBUG("删除过期文件: {}", Entry.path().string());
            }
        }

        if (DeletedCount > 0)
        {
            LNT_LOG_INFO("清理过期文件: {} 个", DeletedCount);
        }

        return DeletedCount;
    }

    FString FJsonStorageProvider::GetStorageStats() const
    {
        int64 TotalFiles = 0;
        int64 TotalSize = 0;

        if (std::filesystem::exists(Config.Path))
        {
            for (const auto &Entry: std::filesystem::directory_iterator(Config.Path))
            {
                if (Entry.is_regular_file() && Entry.path().extension() == ".json")
                {
                    ++TotalFiles;
                    TotalSize += std::filesystem::file_size(Entry.path());
                }
            }
        }

        std::ostringstream SS;
        SS << "存储统计:\n"
                << "  路径: " << Config.Path << "\n"
                << "  文件数: " << TotalFiles << "\n"
                << "  总大小: " << (TotalSize / 1024.0 / 1024.0) << " MB\n"
                << "  缓冲区: " << WriteBuffer.size() << " 条";

        return SS.str();
    }

    FString FJsonStorageProvider::GetCurrentFilePath() const
    {
        // 生成文件名：news_YYYYMMDD_index.json
        auto Now = std::chrono::system_clock::now();
        auto TimeT = std::chrono::system_clock::to_time_t(Now);
        std::tm TM;

#ifdef _WIN32
        localtime_s(&TM, &TimeT);
#else
        localtime_r(&TimeT, &TM);
#endif

        std::ostringstream FileName;
        FileName << Config.Path << "/news_"
                << std::put_time(&TM, "%Y%m%d")
                << "_" << CurrentFileIndex << ".json";

        return FileName.str();
    }

    bool FJsonStorageProvider::ShouldRotate() const
    {
        FString FilePath = GetCurrentFilePath();

        if (!std::filesystem::exists(FilePath))
        {
            return false;
        }

        auto FileSize = std::filesystem::file_size(FilePath);
        auto MaxSize = static_cast<uintmax_t>(Config.RotateSizeMB) * 1024 * 1024;

        return FileSize >= MaxSize;
    }

    void FJsonStorageProvider::RotateFile()
    {
        ++CurrentFileIndex;
        LNT_LOG_INFO("文件轮转，新索引: {}", CurrentFileIndex);
    }

    // ============================================================================
    // FStorageManager 实现
    // ============================================================================

    FStorageManager &FStorageManager::Get()
    {
        static FStorageManager Instance;
        return Instance;
    }

    bool FStorageManager::Initialize(const FStorageConfig &Config)
    {
        Provider = CreateProvider(Config.Type);

        if (!Provider)
        {
            LNT_LOG_ERROR("无法创建存储提供者，类型: {}", static_cast<int>(Config.Type));
            return false;
        }

        return Provider->Initialize(Config);
    }

    void FStorageManager::Shutdown()
    {
        if (Provider)
        {
            Provider->Shutdown();
            Provider.reset();
        }
    }

    TUniquePtr<IStorageProvider> FStorageManager::CreateProvider(EStorageType Type)
    {
        switch (Type)
        {
            case EStorageType::JSON:
                return std::make_unique<FJsonStorageProvider>();

            case EStorageType::CSV:
            case EStorageType::XML:
                // 可以复用 JSON 提供者，在导出时转换格式
                return std::make_unique<FJsonStorageProvider>();

            case EStorageType::MySQL:
            case EStorageType::PostgreSQL:
            case EStorageType::Redis:
            case EStorageType::MongoDB:
                // TODO: 实现数据库存储提供者
                LNT_LOG_WARNING("数据库存储尚未实现，使用 JSON 存储");
                return std::make_unique<FJsonStorageProvider>();

            default:
                return nullptr;
        }
    }
} // namespace LetNewsTool