// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Core/Public/LogManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <mutex>
#include <queue>
#include <thread>
#include <condition_variable>
#include <atomic>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace LetNewsTool
{
    // ============================================================================
    // FLogManager::FImpl - 日志管理器内部实现
    // ============================================================================
    class FLogManager::FImpl
    {
    public:
        FLogConfig Config;
        std::ofstream LogFile;
        std::mutex FileMutex;

        // 异步日志队列
        std::queue<std::pair<ELogLevel, FString> > LogQueue;
        std::mutex QueueMutex;
        std::condition_variable QueueCondVar;
        std::thread AsyncWriterThread;
        std::atomic<bool> bShouldStop{false};

        // 当前日志文件大小
        size_t CurrentFileSize = 0;
        int32 FileIndex = 0;

    public:
        FImpl() = default;

        ~FImpl()
        {
            Stop();
        }

        bool Initialize(const FLogConfig &InConfig)
        {
            Config = InConfig;

            // 创建日志目录
            if (!std::filesystem::exists(Config.LogPath))
            {
                std::filesystem::create_directories(Config.LogPath);
            }

            // 打开日志文件
            if (Config.bLogToFile)
            {
                OpenNewLogFile();
            }

            // 启动异步写入线程
            if (Config.bAsyncWrite)
            {
                bShouldStop = false;
                AsyncWriterThread = std::thread(&FImpl::AsyncWriterLoop, this);
            }

            return true;
        }

        void Stop()
        {
            if (Config.bAsyncWrite && AsyncWriterThread.joinable())
            {
                bShouldStop = true;
                QueueCondVar.notify_all();
                AsyncWriterThread.join();
            }

            // 刷新并关闭文件
            if (LogFile.is_open())
            {
                LogFile.flush();
                LogFile.close();
            }
        }

        void OpenNewLogFile()
        {
            if (LogFile.is_open())
            {
                LogFile.close();
            }

            // 生成文件名：prefix_YYYYMMDD_HHMMSS_index.log
            auto Now = std::chrono::system_clock::now();
            auto TimeT = std::chrono::system_clock::to_time_t(Now);
            std::tm TM;
#ifdef _WIN32
            localtime_s(&TM, &TimeT);
#else
            localtime_r(&TimeT, &TM);
#endif

            std::ostringstream FileName;
            FileName << Config.LogPath << "/" << Config.FilePrefix << "_"
                    << std::put_time(&TM, "%Y%m%d_%H%M%S")
                    << "_" << FileIndex << ".log";

            LogFile.open(FileName.str(), std::ios::app);
            CurrentFileSize = 0;
            FileIndex++;
        }

        void RotateIfNeeded(size_t MessageSize)
        {
            CurrentFileSize += MessageSize;

            size_t MaxSize = static_cast<size_t>(Config.MaxFileSizeMB) * 1024 * 1024;
            if (CurrentFileSize >= MaxSize)
            {
                OpenNewLogFile();
                CleanupOldFiles();
            }
        }

        void CleanupOldFiles()
        {
            // 获取所有日志文件
            std::vector<std::filesystem::path> LogFiles;

            for (const auto &Entry: std::filesystem::directory_iterator(Config.LogPath))
            {
                if (Entry.is_regular_file() && Entry.path().extension() == ".log")
                {
                    LogFiles.push_back(Entry.path());
                }
            }

            // 按修改时间排序
            std::sort(LogFiles.begin(), LogFiles.end(),
                      [](const std::filesystem::path &A, const std::filesystem::path &B)
                      {
                          return std::filesystem::last_write_time(A) > std::filesystem::last_write_time(B);
                      });

            // 删除超出数量的旧文件
            while (static_cast<int32>(LogFiles.size()) > Config.MaxFiles)
            {
                std::filesystem::remove(LogFiles.back());
                LogFiles.pop_back();
            }
        }

        FString FormatLogMessage(ELogLevel Level, const FString &Message)
        {
            auto Now = std::chrono::system_clock::now();
            auto TimeT = std::chrono::system_clock::to_time_t(Now);
            auto Ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                          Now.time_since_epoch()) % 1000;

            std::tm TM;
#ifdef _WIN32
            localtime_s(&TM, &TimeT);
#else
            localtime_r(&TimeT, &TM);
#endif

            // 获取线程ID
            std::ostringstream ThreadIdSS;
            ThreadIdSS << std::this_thread::get_id();

            // 格式化消息
            std::ostringstream SS;
            SS << "[" << std::put_time(&TM, "%Y-%m-%d %H:%M:%S")
                    << "." << std::setfill('0') << std::setw(3) << Ms.count()
                    << "] [" << GetLevelString(Level)
                    << "] [" << ThreadIdSS.str().substr(0, 8)
                    << "] " << Message;

            return SS.str();
        }

        const char *GetLevelString(ELogLevel Level)
        {
            switch (Level)
            {
                case ELogLevel::Debug: return "DEBUG";
                case ELogLevel::Info: return "INFO ";
                case ELogLevel::Warning: return "WARN ";
                case ELogLevel::Error: return "ERROR";
                case ELogLevel::Fatal: return "FATAL";
                default: return "?????";
            }
        }

        void WriteLog(ELogLevel Level, const FString &Message)
        {
            FString FormattedMessage = FormatLogMessage(Level, Message);

            if (Config.bAsyncWrite)
            {
                // 异步写入
                std::lock_guard<std::mutex> Lock(QueueMutex);
                LogQueue.push({Level, FormattedMessage});
                QueueCondVar.notify_one();
            } else
            {
                // 同步写入
                WriteLogDirect(Level, FormattedMessage);
            }
        }

        void WriteLogDirect(ELogLevel Level, const FString &FormattedMessage)
        {
            // 输出到控制台
            if (Config.bLogToConsole)
            {
                // 根据级别设置颜色
                std::ostream &Out = (Level >= ELogLevel::Error) ? std::cerr : std::cout;

#ifdef _WIN32
                // Windows 控制台颜色
                HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
                WORD Color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;

                switch (Level)
                {
                    case ELogLevel::Debug: Color = FOREGROUND_GREEN | FOREGROUND_BLUE;
                        break;
                    case ELogLevel::Info: Color = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
                        break;
                    case ELogLevel::Warning: Color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
                        break;
                    case ELogLevel::Error: Color = FOREGROUND_RED | FOREGROUND_INTENSITY;
                        break;
                    case ELogLevel::Fatal: Color = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
                        break;
                    default: break;
                }

                SetConsoleTextAttribute(hConsole, Color);
                Out << FormattedMessage << std::endl;
                SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
                // ANSI 颜色码
                const char *ColorCode = "\033[0m";
                switch (Level)
                {
                    case ELogLevel::Debug: ColorCode = "\033[36m";
                        break; // Cyan
                    case ELogLevel::Info: ColorCode = "\033[32m";
                        break; // Green
                    case ELogLevel::Warning: ColorCode = "\033[33m";
                        break; // Yellow
                    case ELogLevel::Error: ColorCode = "\033[31m";
                        break; // Red
                    case ELogLevel::Fatal: ColorCode = "\033[35m";
                        break; // Magenta
                    default: break;
                }

                Out << ColorCode << FormattedMessage << "\033[0m" << std::endl;
#endif
            }

            // 输出到文件
            if (Config.bLogToFile && LogFile.is_open())
            {
                std::lock_guard<std::mutex> Lock(FileMutex);
                LogFile << FormattedMessage << std::endl;
                RotateIfNeeded(FormattedMessage.size() + 1);
            }
        }

        void AsyncWriterLoop()
        {
            while (!bShouldStop)
            {
                std::unique_lock<std::mutex> Lock(QueueMutex);

                QueueCondVar.wait(Lock, [this]
                {
                    return !LogQueue.empty() || bShouldStop;
                });

                // 处理队列中的所有消息
                while (!LogQueue.empty())
                {
                    auto LogEntry = std::move(LogQueue.front());
                    LogQueue.pop();
                    Lock.unlock();

                    WriteLogDirect(LogEntry.first, LogEntry.second);

                    Lock.lock();
                }
            }

            // 处理剩余消息
            std::lock_guard<std::mutex> Lock(QueueMutex);
            while (!LogQueue.empty())
            {
                auto LogEntry = std::move(LogQueue.front());
                LogQueue.pop();
                WriteLogDirect(LogEntry.first, LogEntry.second);
            }
        }

        void Flush()
        {
            if (LogFile.is_open())
            {
                std::lock_guard<std::mutex> Lock(FileMutex);
                LogFile.flush();
            }
        }
    };

    // ============================================================================
    // FLogManager 实现
    // ============================================================================

    FLogManager &FLogManager::Get()
    {
        static FLogManager Instance;
        return Instance;
    }

    bool FLogManager::Initialize(const FLogConfig &Config)
    {
        if (bInitialized)
        {
            return true;
        }

        this->Config = Config;
        CurrentLevel = Config.Level;

        Impl = std::make_unique<FImpl>();
        bInitialized = Impl->Initialize(Config);

        if (bInitialized)
        {
            Info("日志系统初始化完成，级别: {}", GetLevelString(CurrentLevel));
        }

        return bInitialized;
    }

    void FLogManager::Shutdown()
    {
        if (!bInitialized)
        {
            return;
        }

        Info("日志系统关闭中...");

        if (Impl)
        {
            Impl->Stop();
            Impl.reset();
        }

        bInitialized = false;
    }

    void FLogManager::LogImpl(ELogLevel Level, const FString &Message)
    {
        if (!bInitialized || !Impl)
        {
            // 未初始化时直接输出到控制台
            std::cout << "[" << GetLevelString(Level) << "] " << Message << std::endl;
            return;
        }

        Impl->WriteLog(Level, Message);
    }

    void FLogManager::Flush()
    {
        if (Impl)
        {
            Impl->Flush();
        }
    }

    const char *FLogManager::GetLevelString(ELogLevel Level) const
    {
        switch (Level)
        {
            case ELogLevel::Debug: return "DEBUG";
            case ELogLevel::Info: return "INFO";
            case ELogLevel::Warning: return "WARNING";
            case ELogLevel::Error: return "ERROR";
            case ELogLevel::Fatal: return "FATAL";
            default: return "UNKNOWN";
        }
    }
} // namespace LetNewsTool
