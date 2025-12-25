// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

/**
 * Network 模块单元测试
 */

#include "Network/Public/HttpClient.h"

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
#define EXPECT_GE(a, b) if (!((a) >= (b))) { return false; }
#define EXPECT_LT(a, b) if (!((a) < (b))) { return false; }
#define EXPECT_LE(a, b) if (!((a) <= (b))) { return false; }

// ============================================================================
// FHttpRequest 测试
// ============================================================================

TEST(HttpRequest_DefaultValues)
{
    FHttpRequest Request;

    EXPECT_TRUE(Request.Url.empty());
    EXPECT_EQ(Request.Method, EHttpMethod::Get);
    EXPECT_EQ(Request.TimeoutSec, 30);
    EXPECT_TRUE(Request.bFollowRedirects);

    return true;
}

TEST(HttpRequest_SetValues)
{
    FHttpRequest Request;
    Request.Url = "https://example.com";
    Request.Method = EHttpMethod::Post;
    Request.Body = "{\"key\": \"value\"}";
    Request.TimeoutSec = 60;

    EXPECT_EQ(Request.Url, "https://example.com");
    EXPECT_EQ(Request.Method, EHttpMethod::Post);
    EXPECT_FALSE(Request.Body.empty());
    EXPECT_EQ(Request.TimeoutSec, 60);

    return true;
}

TEST(HttpRequest_Headers)
{
    FHttpRequest Request;
    Request.Headers.emplace_back("Content-Type", "application/json");
    Request.Headers.emplace_back("Authorization", "Bearer token");

    EXPECT_EQ(Request.Headers.size(), 2);
    EXPECT_EQ(Request.Headers[0].first, "Content-Type");
    EXPECT_EQ(Request.Headers[1].second, "Bearer token");

    return true;
}

// ============================================================================
// FHttpResponse 测试
// ============================================================================

TEST(HttpResponse_DefaultValues)
{
    FHttpResponse Response;

    EXPECT_EQ(Response.StatusCode, 0);
    EXPECT_FALSE(Response.bSuccess);
    EXPECT_TRUE(Response.Body.empty());

    return true;
}

TEST(HttpResponse_IsSuccessStatusCode)
{
    FHttpResponse Response;

    Response.StatusCode = 200;
    EXPECT_TRUE(Response.IsSuccessStatusCode());

    Response.StatusCode = 201;
    EXPECT_TRUE(Response.IsSuccessStatusCode());

    Response.StatusCode = 299;
    EXPECT_TRUE(Response.IsSuccessStatusCode());

    Response.StatusCode = 300;
    EXPECT_FALSE(Response.IsSuccessStatusCode());

    Response.StatusCode = 404;
    EXPECT_FALSE(Response.IsSuccessStatusCode());

    Response.StatusCode = 500;
    EXPECT_FALSE(Response.IsSuccessStatusCode());

    return true;
}

TEST(HttpResponse_GetHeader_Found)
{
    FHttpResponse Response;
    Response.Headers.emplace_back("Content-Type", "text/html");
    Response.Headers.emplace_back("Content-Length", "1234");

    auto ContentType = Response.GetHeader("Content-Type");

    EXPECT_TRUE(ContentType.has_value());
    EXPECT_EQ(ContentType.value(), "text/html");

    return true;
}

TEST(HttpResponse_GetHeader_NotFound)
{
    FHttpResponse Response;
    Response.Headers.emplace_back("Content-Type", "text/html");

    auto Missing = Response.GetHeader("X-Custom-Header");

    EXPECT_FALSE(Missing.has_value());

    return true;
}

TEST(HttpResponse_GetHeader_CaseSensitive)
{
    FHttpResponse Response;
    Response.Headers.emplace_back("Content-Type", "text/html");

    // 当前实现是大小写敏感的
    auto Lower = Response.GetHeader("content-type");

    EXPECT_FALSE(Lower.has_value()); // 大小写不匹配

    return true;
}

// ============================================================================
// FHttpClientCurl 测试
// ============================================================================

TEST(HttpClient_Initialize)
{
    FHttpClientCurl Client;

    bool Result = Client.Initialize();

    EXPECT_TRUE(Result);

    Client.Shutdown();

    return true;
}

TEST(HttpClient_SetDefaultHeaders)
{
    FHttpClientCurl Client;
    Client.Initialize();

    TArray<std::pair<FString, FString> > Headers = {
        {"User-Agent", "TestClient/1.0"},
        {"Accept", "application/json"}
    };

    Client.SetDefaultHeaders(Headers);

    // 验证设置成功（通过后续请求验证）

    Client.Shutdown();

    return true;
}

TEST(HttpClient_SetProxy)
{
    FHttpClientCurl Client;
    Client.Initialize();

    Client.SetProxy("http://proxy.example.com:8080");

    // 代理设置不会立即生效，需要实际请求时验证

    Client.Shutdown();

    return true;
}

TEST(HttpClient_SetTimeout)
{
    FHttpClientCurl Client;
    Client.Initialize();

    Client.SetTimeout(5, 30);

    Client.Shutdown();

    return true;
}

// ============================================================================
// 网络请求测试（需要网络连接）
// 这些测试可能因网络问题失败，仅供参考
// ============================================================================

TEST(HttpClient_Get_Success)
{
    // 跳过需要网络的测试
    std::cout << "  [SKIP] 需要网络连接" << std::endl;
    return true;

    /*
    FHttpClientCurl Client;
    Client.Initialize();
    
    FHttpResponse Response = Client.Get("https://httpbin.org/get");
    
    EXPECT_TRUE(Response.bSuccess);
    EXPECT_EQ(Response.StatusCode, 200);
    EXPECT_FALSE(Response.Body.empty());
    
    Client.Shutdown();
    
    return true;
    */
}

TEST(HttpClient_Get_NotFound)
{
    std::cout << "  [SKIP] 需要网络连接" << std::endl;
    return true;

    /*
    FHttpClientCurl Client;
    Client.Initialize();
    
    FHttpResponse Response = Client.Get("https://httpbin.org/status/404");
    
    EXPECT_TRUE(Response.bSuccess);  // HTTP 请求本身成功
    EXPECT_EQ(Response.StatusCode, 404);
    EXPECT_FALSE(Response.IsSuccessStatusCode());
    
    Client.Shutdown();
    
    return true;
    */
}

TEST(HttpClient_Post_Json)
{
    std::cout << "  [SKIP] 需要网络连接" << std::endl;
    return true;

    /*
    FHttpClientCurl Client;
    Client.Initialize();
    
    FHttpRequest Request;
    Request.Url = "https://httpbin.org/post";
    Request.Method = EHttpMethod::Post;
    Request.Body = R"({"key": "value"})";
    Request.Headers.emplace_back("Content-Type", "application/json");
    
    FHttpResponse Response = Client.Execute(Request);
    
    EXPECT_TRUE(Response.bSuccess);
    EXPECT_EQ(Response.StatusCode, 200);
    EXPECT_TRUE(Response.Body.find("value") != FString::npos);
    
    Client.Shutdown();
    
    return true;
    */
}

// ============================================================================
// 注册函数
// ============================================================================

void RegisterNetworkTests()
{
    // 测试已通过静态初始化自动注册
}