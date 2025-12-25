// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Network/Public/HttpClient.h"
#include "Core/Public/LogManager.h"

#include <sstream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>

// libcurl 头文件
#include <curl/curl.h>

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wldap32.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "normaliz.lib")
#endif

#define HAS_LIBCURL 1

namespace LetNewsTool
{
    // ============================================================================
    // FHttpResponse 实现
    // ============================================================================

    TOptional<FString> FHttpResponse::GetHeader(const FString &Name) const
    {
        for (const auto &Header: Headers)
        {
            if (Header.first == Name)
            {
                return Header.second;
            }
        }
        return std::nullopt;
    }

    // ============================================================================
    // libcurl 回调函数
    // ============================================================================

#if HAS_LIBCURL

    namespace
    {
        /**
     * 写入回调 - 接收响应体
     */
        size_t WriteCallback(char *Ptr, size_t Size, size_t NMemb, void *UserData)
        {
            size_t TotalSize = Size * NMemb;
            FString *Response = static_cast<FString *>(UserData);
            Response->append(Ptr, TotalSize);
            return TotalSize;
        }

        /**
     * 头部回调 - 接收响应头
     */
        size_t HeaderCallback(char *Buffer, size_t Size, size_t NItems, void *UserData)
        {
            size_t TotalSize = Size * NItems;
            auto *Headers = static_cast<TArray<std::pair<FString, FString> > *>(UserData);

            FString HeaderLine(Buffer, TotalSize);

            // 去除换行符
            while (!HeaderLine.empty() && (HeaderLine.back() == '\r' || HeaderLine.back() == '\n'))
            {
                HeaderLine.pop_back();
            }

            // 解析 "Name: Value" 格式
            size_t ColonPos = HeaderLine.find(':');
            if (ColonPos != FString::npos)
            {
                FString Name = HeaderLine.substr(0, ColonPos);
                FString Value = HeaderLine.substr(ColonPos + 1);

                // 去除前导空格
                while (!Value.empty() && Value.front() == ' ')
                {
                    Value.erase(Value.begin());
                }

                Headers->emplace_back(Name, Value);
            }

            return TotalSize;
        }
    } // anonymous namespace

#endif // HAS_LIBCURL

    // ============================================================================
    // FHttpClientCurl 实现
    // ============================================================================

    FHttpClientCurl::FHttpClientCurl()
    {
#if HAS_LIBCURL
        // 全局初始化 libcurl（仅需调用一次）
        static bool bCurlInitialized = false;
        if (!bCurlInitialized)
        {
            curl_global_init(CURL_GLOBAL_ALL);
            bCurlInitialized = true;
        }
#endif
    }

    FHttpClientCurl::~FHttpClientCurl()
    {
        Shutdown();
    }

    bool FHttpClientCurl::Initialize()
    {
        bInitialized = true;
        LNT_LOG_INFO("HTTP 客户端初始化完成");
        return true;
    }

    void FHttpClientCurl::Shutdown()
    {
        bInitialized = false;
    }

    FHttpResponse FHttpClientCurl::Get(const FString &Url)
    {
        FHttpRequest Request;
        Request.Url = Url;
        Request.Method = EHttpMethod::Get;
        Request.TimeoutSec = RequestTimeoutSec;

        return Execute(Request);
    }

    FHttpResponse FHttpClientCurl::Post(const FString &Url, const FString &Body)
    {
        FHttpRequest Request;
        Request.Url = Url;
        Request.Method = EHttpMethod::Post;
        Request.Body = Body;
        Request.TimeoutSec = RequestTimeoutSec;

        return Execute(Request);
    }

    FHttpResponse FHttpClientCurl::Execute(const FHttpRequest &Request)
    {
        FHttpResponse Response;

        auto StartTime = std::chrono::steady_clock::now();

#if HAS_LIBCURL
        CURL *Curl = curl_easy_init();

        if (!Curl)
        {
            Response.bSuccess = false;
            Response.ErrorMessage = "Failed to initialize CURL handle";
            LNT_LOG_ERROR("CURL 初始化失败");
            return Response;
        }

        FString ResponseBody;

        // 设置 URL
        curl_easy_setopt(Curl, CURLOPT_URL, Request.Url.c_str());

        // 设置回调
        curl_easy_setopt(Curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(Curl, CURLOPT_WRITEDATA, &ResponseBody);
        curl_easy_setopt(Curl, CURLOPT_HEADERFUNCTION, HeaderCallback);
        curl_easy_setopt(Curl, CURLOPT_HEADERDATA, &Response.Headers);

        // 设置超时
        curl_easy_setopt(Curl, CURLOPT_CONNECTTIMEOUT, ConnectTimeoutSec);
        curl_easy_setopt(Curl, CURLOPT_TIMEOUT, Request.TimeoutSec);

        // 设置重定向
        if (Request.bFollowRedirects)
        {
            curl_easy_setopt(Curl, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(Curl, CURLOPT_MAXREDIRS, 10L);
        }

        // 设置代理
        if (!ProxyUrl.empty())
        {
            curl_easy_setopt(Curl, CURLOPT_PROXY, ProxyUrl.c_str());
        } else if (!Request.ProxyUrl.empty())
        {
            curl_easy_setopt(Curl, CURLOPT_PROXY, Request.ProxyUrl.c_str());
        }

        // 设置请求头
        struct curl_slist *HeaderList = nullptr;

        // 添加默认请求头
        for (const auto &Header: DefaultHeaders)
        {
            FString HeaderLine = Header.first + ": " + Header.second;
            HeaderList = curl_slist_append(HeaderList, HeaderLine.c_str());
        }

        // 添加请求特定头
        for (const auto &Header: Request.Headers)
        {
            FString HeaderLine = Header.first + ": " + Header.second;
            HeaderList = curl_slist_append(HeaderList, HeaderLine.c_str());
        }

        if (HeaderList)
        {
            curl_easy_setopt(Curl, CURLOPT_HTTPHEADER, HeaderList);
        }

        // 设置 Cookie
        if (!Request.Cookie.empty())
        {
            curl_easy_setopt(Curl, CURLOPT_COOKIE, Request.Cookie.c_str());
        }

        // 设置请求方法和请求体
        switch (Request.Method)
        {
            case EHttpMethod::Post:
                curl_easy_setopt(Curl, CURLOPT_POST, 1L);
                curl_easy_setopt(Curl, CURLOPT_POSTFIELDS, Request.Body.c_str());
                curl_easy_setopt(Curl, CURLOPT_POSTFIELDSIZE, Request.Body.size());
                break;

            case EHttpMethod::Put:
                curl_easy_setopt(Curl, CURLOPT_CUSTOMREQUEST, "PUT");
                curl_easy_setopt(Curl, CURLOPT_POSTFIELDS, Request.Body.c_str());
                curl_easy_setopt(Curl, CURLOPT_POSTFIELDSIZE, Request.Body.size());
                break;

            case EHttpMethod::Delete:
                curl_easy_setopt(Curl, CURLOPT_CUSTOMREQUEST, "DELETE");
                break;

            case EHttpMethod::Get:
            default:
                curl_easy_setopt(Curl, CURLOPT_HTTPGET, 1L);
                break;
        }

        // SSL 设置
        curl_easy_setopt(Curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(Curl, CURLOPT_SSL_VERIFYHOST, 2L);

        // 执行请求
        CURLcode Result = curl_easy_perform(Curl);

        if (Result == CURLE_OK)
        {
            Response.bSuccess = true;
            Response.Body = std::move(ResponseBody);

            // 获取状态码
            long StatusCode = 0;
            curl_easy_getinfo(Curl, CURLINFO_RESPONSE_CODE, &StatusCode);
            Response.StatusCode = static_cast<int32>(StatusCode);

            // 获取最终 URL
            char *FinalUrl = nullptr;
            curl_easy_getinfo(Curl, CURLINFO_EFFECTIVE_URL, &FinalUrl);
            if (FinalUrl)
            {
                Response.FinalUrl = FinalUrl;
            }
        } else
        {
            Response.bSuccess = false;
            Response.ErrorMessage = curl_easy_strerror(Result);
            LNT_LOG_ERROR("HTTP 请求失败: {} - {}", Request.Url, Response.ErrorMessage);
        }

        // 清理
        if (HeaderList)
        {
            curl_slist_free_all(HeaderList);
        }

        curl_easy_cleanup(Curl);

#else
        // 无 libcurl 时的模拟实现
        LNT_LOG_WARNING("libcurl 未安装，使用模拟 HTTP 响应");

        Response.StatusCode = 200;
        Response.bSuccess = true;
        Response.Body = R"({
        "status": "mock",
        "message": "libcurl not available, returning mock response",
        "url": ")" + Request.Url + R"("
    })";
        Response.FinalUrl = Request.Url;

#endif // HAS_LIBCURL

        // 计算响应时间
        auto EndTime = std::chrono::steady_clock::now();
        Response.ResponseTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            EndTime - StartTime).count();

        if (Response.bSuccess)
        {
            LNT_LOG_DEBUG("HTTP 请求成功: {} ({}ms, {}字节)",
                          Request.Url, Response.ResponseTimeMs, Response.Body.size());
        }

        return Response;
    }

    void FHttpClientCurl::ExecuteAsync(const FHttpRequest &Request, FOnHttpComplete OnComplete)
    {
        // 使用独立线程执行异步请求
        std::thread([this, Request, OnComplete = std::move(OnComplete)]()
        {
            FHttpResponse Response = Execute(Request);

            if (OnComplete)
            {
                OnComplete(Response);
            }
        }).detach();
    }

    void FHttpClientCurl::SetDefaultHeaders(const TArray<std::pair<FString, FString> > &Headers)
    {
        DefaultHeaders = Headers;
    }

    void FHttpClientCurl::CancelAll()
    {
        // TODO: 实现请求取消逻辑
        LNT_LOG_WARNING("CancelAll 尚未实现");
    }

    void FHttpClientCurl::SetTimeout(int32 ConnectSec, int32 RequestSec)
    {
        ConnectTimeoutSec = ConnectSec;
        RequestTimeoutSec = RequestSec;
    }

    // ============================================================================
    // FAsyncHttpManager 实现
    // ============================================================================

    class FAsyncHttpManager::FImpl
    {
    public:
        struct FPendingRequest
        {
            uint64 RequestId;
            FHttpRequest Request;
            FOnHttpComplete OnComplete;
            bool bCancelled = false;
        };

        std::queue<FPendingRequest> RequestQueue;
        std::mutex QueueMutex;
        std::condition_variable QueueCondVar;

        std::vector<std::thread> WorkerThreads;
        std::atomic<bool> bShouldStop{false};
        std::atomic<int32> PendingCount{0};
        std::atomic<uint64> NextRequestId{1};

        int32 MaxConcurrency = 10;

        FHttpClientCurl HttpClient;

    public:
        bool Initialize(int32 InMaxConcurrency)
        {
            MaxConcurrency = InMaxConcurrency;
            bShouldStop = false;

            HttpClient.Initialize();

            // 创建工作线程
            WorkerThreads.reserve(MaxConcurrency);
            for (int32 i = 0; i < MaxConcurrency; ++i)
            {
                WorkerThreads.emplace_back(&FImpl::WorkerThread, this);
            }

            LNT_LOG_INFO("异步 HTTP 管理器初始化完成，并发数: {}", MaxConcurrency);

            return true;
        }

        void Shutdown()
        {
            bShouldStop = true;
            QueueCondVar.notify_all();

            for (auto &Thread: WorkerThreads)
            {
                if (Thread.joinable())
                {
                    Thread.join();
                }
            }

            WorkerThreads.clear();
            HttpClient.Shutdown();
        }

        uint64 SubmitRequest(const FHttpRequest &Request, FOnHttpComplete OnComplete)
        {
            uint64 RequestId = NextRequestId.fetch_add(1);

            {
                std::lock_guard<std::mutex> Lock(QueueMutex);
                RequestQueue.push({RequestId, Request, std::move(OnComplete), false});
                ++PendingCount;
            }

            QueueCondVar.notify_one();

            LNT_LOG_DEBUG("提交异步请求: {} (ID: {})", Request.Url, RequestId);

            return RequestId;
        }

        void CancelRequest(uint64 RequestId)
        {
            std::lock_guard<std::mutex> Lock(QueueMutex);

            // 无法直接从队列中删除，标记取消
            // 实际实现需要更复杂的数据结构
            LNT_LOG_DEBUG("取消请求: {}", RequestId);
        }

        int32 GetPendingCount() const
        {
            return PendingCount.load();
        }

        void WaitAll()
        {
            while (PendingCount > 0)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

    private:
        void WorkerThread()
        {
            while (!bShouldStop)
            {
                FPendingRequest PendingRequest;

                {
                    std::unique_lock<std::mutex> Lock(QueueMutex);

                    QueueCondVar.wait(Lock, [this]
                    {
                        return bShouldStop || !RequestQueue.empty();
                    });

                    if (bShouldStop && RequestQueue.empty())
                    {
                        return;
                    }

                    PendingRequest = std::move(RequestQueue.front());
                    RequestQueue.pop();
                }

                if (!PendingRequest.bCancelled)
                {
                    FHttpResponse Response = HttpClient.Execute(PendingRequest.Request);

                    if (PendingRequest.OnComplete)
                    {
                        try
                        {
                            PendingRequest.OnComplete(Response);
                        } catch (const std::exception &E)
                        {
                            LNT_LOG_ERROR("HTTP 回调异常: {}", E.what());
                        }
                    }
                }

                --PendingCount;
            }
        }
    };

    FAsyncHttpManager &FAsyncHttpManager::Get()
    {
        static FAsyncHttpManager Instance;
        return Instance;
    }

    bool FAsyncHttpManager::Initialize(int32 MaxConcurrency)
    {
        Impl = std::make_unique<FImpl>();
        return Impl->Initialize(MaxConcurrency);
    }

    void FAsyncHttpManager::Shutdown()
    {
        if (Impl)
        {
            Impl->Shutdown();
            Impl.reset();
        }
    }

    uint64 FAsyncHttpManager::SubmitRequest(const FHttpRequest &Request, FOnHttpComplete OnComplete)
    {
        if (!Impl)
        {
            return 0;
        }
        return Impl->SubmitRequest(Request, std::move(OnComplete));
    }

    void FAsyncHttpManager::CancelRequest(uint64 RequestId)
    {
        if (Impl)
        {
            Impl->CancelRequest(RequestId);
        }
    }

    int32 FAsyncHttpManager::GetPendingCount() const
    {
        if (!Impl)
        {
            return 0;
        }
        return Impl->GetPendingCount();
    }

    void FAsyncHttpManager::WaitAll()
    {
        if (Impl)
        {
            Impl->WaitAll();
        }
    }
} // namespace LetNewsTool