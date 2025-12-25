// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "Core/Public/CoreTypes.h"

namespace LetNewsTool
{
    /**
     * FHttpRequest - HTTP请求结构
     */
    struct LNT_API FHttpRequest
    {
        /** 请求URL */
        FString Url;

        /** 请求方法 */
        EHttpMethod Method = EHttpMethod::Get;

        /** 请求头 */
        TArray<std::pair<FString, FString> > Headers;

        /** 请求体（POST/PUT） */
        FString Body;

        /** 超时时间（秒） */
        int32 TimeoutSec = 30;

        /** 是否跟随重定向 */
        bool bFollowRedirects = true;

        /** 代理设置 */
        FString ProxyUrl;

        /** Cookie */
        FString Cookie;
    };

    /**
     * FHttpResponse - HTTP响应结构
     */
    struct LNT_API FHttpResponse
    {
        /** 状态码 */
        int32 StatusCode = 0;

        /** 响应头 */
        TArray<std::pair<FString, FString> > Headers;

        /** 响应体 */
        FString Body;

        /** 响应时间（毫秒） */
        int64 ResponseTimeMs = 0;

        /** 是否成功 */
        bool bSuccess = false;

        /** 错误信息 */
        FString ErrorMessage;

        /** 最终URL（重定向后） */
        FString FinalUrl;

        /** 获取响应头 */
        TOptional<FString> GetHeader(const FString &Name) const;

        /** 检查是否为成功状态码 */
        bool IsSuccessStatusCode() const
        {
            return StatusCode >= 200 && StatusCode < 300;
        }
    };

    /** HTTP完成回调 */
    DECLARE_DELEGATE_OneParam(FOnHttpComplete, const FHttpResponse &);

    /** HTTP进度回调 */
    DECLARE_DELEGATE_TwoParams(FOnHttpProgress, int64 /* BytesReceived */, int64 /* TotalBytes */);

    /**
     * IHttpClient - HTTP客户端接口
     */
    class LNT_API IHttpClient
    {
    public:
        virtual ~IHttpClient() = default;

        /**
         * 同步GET请求
         * @param Url 请求URL
         * @return HTTP响应
         */
        virtual FHttpResponse Get(const FString &Url) = 0;

        /**
         * 同步POST请求
         * @param Url 请求URL
         * @param Body 请求体
         * @return HTTP响应
         */
        virtual FHttpResponse Post(const FString &Url, const FString &Body) = 0;

        /**
         * 执行HTTP请求
         * @param Request 请求结构
         * @return HTTP响应
         */
        virtual FHttpResponse Execute(const FHttpRequest &Request) = 0;

        /**
         * 异步执行HTTP请求
         * @param Request 请求结构
         * @param OnComplete 完成回调
         */
        virtual void ExecuteAsync(const FHttpRequest &Request, FOnHttpComplete OnComplete) = 0;

        /**
         * 设置默认请求头
         */
        virtual void SetDefaultHeaders(const TArray<std::pair<FString, FString> > &Headers) = 0;

        /**
         * 设置代理
         */
        virtual void SetProxy(const FString &ProxyUrl) = 0;

        /**
         * 取消所有请求
         */
        virtual void CancelAll() = 0;
    };

    /**
     * FHttpClientCurl - 基于libcurl的HTTP客户端实现
     */
    class LNT_API FHttpClientCurl : public IHttpClient
    {
    private:
        /** 默认请求头 */
        TArray<std::pair<FString, FString> > DefaultHeaders;

        /** 代理URL */
        FString ProxyUrl;

        /** 连接超时（秒） */
        int32 ConnectTimeoutSec = 10;

        /** 请求超时（秒） */
        int32 RequestTimeoutSec = 30;

        /** 是否已初始化 */
        bool bInitialized = false;

    public:
        /** 构造函数 */
        FHttpClientCurl();

        /** 析构函数 */
        ~FHttpClientCurl();

        /** 初始化 */
        bool Initialize();

        /** 关闭 */
        void Shutdown();

        // ========================================================================
        // IHttpClient 接口实现
        // ========================================================================

        virtual FHttpResponse Get(const FString &Url) override;

        virtual FHttpResponse Post(const FString &Url, const FString &Body) override;

        virtual FHttpResponse Execute(const FHttpRequest &Request) override;

        virtual void ExecuteAsync(const FHttpRequest &Request, FOnHttpComplete OnComplete) override;

        virtual void SetDefaultHeaders(const TArray<std::pair<FString, FString> > &Headers) override;

        virtual void SetProxy(const FString &InProxyUrl) override { ProxyUrl = InProxyUrl; }

        virtual void CancelAll() override;

        /** 设置超时 */
        void SetTimeout(int32 ConnectSec, int32 RequestSec);

    private:
        /** 构建curl请求 */
        void *BuildCurlRequest(const FHttpRequest &Request);

        /** 解析响应头 */
        static void ParseResponseHeaders(const FString &HeaderData, FHttpResponse &Response);
    };

    /**
     * FAsyncHttpManager - 异步HTTP管理器
     * 基于C++20协程的异步请求管理
     */
    class LNT_API FAsyncHttpManager
    {
    public:
        /** 单例获取 */
        static FAsyncHttpManager &Get();

        /** 初始化 */
        bool Initialize(int32 MaxConcurrency = 10);

        /** 关闭 */
        void Shutdown();

        /**
         * 提交异步请求
         * @param Request 请求结构
         * @param OnComplete 完成回调
         * @return 请求ID
         */
        uint64 SubmitRequest(const FHttpRequest &Request, FOnHttpComplete OnComplete);

        /**
         * 取消请求
         * @param RequestId 请求ID
         */
        void CancelRequest(uint64 RequestId);

        /**
         * 获取待处理请求数
         */
        int32 GetPendingCount() const;

        /**
         * 等待所有请求完成
         */
        void WaitAll();

    private:
        FAsyncHttpManager() = default;

        ~FAsyncHttpManager() = default;

        FAsyncHttpManager(const FAsyncHttpManager &) = delete;

        FAsyncHttpManager &operator=(const FAsyncHttpManager &) = delete;

        class FImpl;
        TUniquePtr<FImpl> Impl;
    };
} // namespace LetNewsTool
