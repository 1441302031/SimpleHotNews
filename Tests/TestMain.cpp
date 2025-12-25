// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

/**
 * 测试主入口
 * 支持多种测试框架或独立运行
 */

#include <iostream>
#include <vector>
#include <functional>
#include <string>

// ============================================================================
// 简单测试框架（无外部依赖）
// ============================================================================

namespace SimpleTest
{
    struct TestCase
    {
        std::string Name;
        std::function<bool()> Func;
    };

    std::vector<TestCase> &GetTestCases()
    {
        static std::vector<TestCase> Cases;
        return Cases;
    }

    bool RegisterTest(const std::string &Name, std::function<bool()> Func)
    {
        GetTestCases().push_back({Name, Func});
        return true;
    }

    int RunAllTests()
    {
        int Passed = 0;
        int Failed = 0;

        std::cout << "\n========================================" << std::endl;
        std::cout << "  运行测试 (" << GetTestCases().size() << " 个)" << std::endl;
        std::cout << "========================================\n" << std::endl;

        for (const auto &Test: GetTestCases())
        {
            std::cout << "[RUN] " << Test.Name << "... ";
            std::cout.flush();

            try
            {
                if (Test.Func())
                {
                    std::cout << "✅ PASSED" << std::endl;
                    ++Passed;
                } else
                {
                    std::cout << "❌ FAILED" << std::endl;
                    ++Failed;
                }
            } catch (const std::exception &E)
            {
                std::cout << "❌ EXCEPTION: " << E.what() << std::endl;
                ++Failed;
            } catch (...)
            {
                std::cout << "❌ UNKNOWN EXCEPTION" << std::endl;
                ++Failed;
            }
        }

        std::cout << "\n========================================" << std::endl;
        std::cout << "  测试结果: " << Passed << " 通过, " << Failed << " 失败" << std::endl;
        std::cout << "========================================\n" << std::endl;

        return Failed;
    }
}

// 宏定义简化测试注册
#define TEST(TestName) \
    bool TestName##_Impl(); \
    static bool TestName##_Registered = SimpleTest::RegisterTest(#TestName, TestName##_Impl); \
    bool TestName##_Impl()

#define EXPECT_TRUE(expr) \
    if (!(expr)) { std::cerr << "  断言失败: " #expr << std::endl; return false; }

#define EXPECT_FALSE(expr) \
    if (expr) { std::cerr << "  断言失败: !" #expr << std::endl; return false; }

#define EXPECT_EQ(a, b) \
    if ((a) != (b)) { std::cerr << "  断言失败: " #a " == " #b << std::endl; return false; }

#define EXPECT_NE(a, b) \
    if ((a) == (b)) { std::cerr << "  断言失败: " #a " != " #b << std::endl; return false; }

#define EXPECT_GT(a, b) \
    if (!((a) > (b))) { std::cerr << "  断言失败: " #a " > " #b << std::endl; return false; }

#define EXPECT_LT(a, b) \
    if (!((a) < (b))) { std::cerr << "  断言失败: " #a " < " #b << std::endl; return false; }

// ============================================================================
// 声明外部测试
// ============================================================================

// CoreTests.cpp
void RegisterCoreTests();

// ParserTests.cpp
void RegisterParserTests();

// NetworkTests.cpp
void RegisterNetworkTests();

// ============================================================================
// 主函数
// ============================================================================

int main(int argc, char *argv[])
{
    std::cout << R"(
    ╔═══════════════════════════════════════════════════════════╗
    ║                                                           ║
    ║     🧪 热点新闻爬虫 单元测试                              ║
    ║                                                           ║
    ╚═══════════════════════════════════════════════════════════╝
    )" << std::endl;

    // 注册测试
    RegisterCoreTests();
    RegisterParserTests();
    RegisterNetworkTests();

    // 运行测试
    int FailedCount = SimpleTest::RunAllTests();

    return FailedCount > 0 ? 1 : 0;
}