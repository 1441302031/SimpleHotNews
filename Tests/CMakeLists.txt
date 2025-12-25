# ============================================================================
# 测试模块 CMake 配置
# ============================================================================

cmake_minimum_required(VERSION 3.20)

# 查找测试框架（优先使用 Catch2，也支持 Google Test）
find_package(Catch2 QUIET)
find_package(GTest QUIET)

if (Catch2_FOUND)
    message(STATUS "Using Catch2 for testing")
    set(TEST_FRAMEWORK "Catch2")
elseif (GTest_FOUND)
    message(STATUS "Using Google Test for testing")
    set(TEST_FRAMEWORK "GTest")
else ()
    message(STATUS "No test framework found, using simple test runner")
    set(TEST_FRAMEWORK "Simple")
endif ()

# 测试源文件
set(TEST_SOURCES
        TestMain.cpp
        CoreTests.cpp
        ParserTests.cpp
        NetworkTests.cpp
)

# 创建测试可执行文件
add_executable(LetNewsToolTests ${TEST_SOURCES})

# 包含目录
target_include_directories(LetNewsToolTests PRIVATE
        ${CMAKE_SOURCE_DIR}/Source
        ${CMAKE_SOURCE_DIR}/ThirdParty/rapidjson/include
        ${CMAKE_SOURCE_DIR}/ThirdParty/spdlog/include
)

# 链接源代码（作为库或直接编译）
target_sources(LetNewsToolTests PRIVATE
        ${CMAKE_SOURCE_DIR}/Source/Core/Private/NewsItem.cpp
        ${CMAKE_SOURCE_DIR}/Source/Core/Private/CrawlerConfig.cpp
        ${CMAKE_SOURCE_DIR}/Source/Core/Private/LogManager.cpp
        ${CMAKE_SOURCE_DIR}/Source/Core/Private/TaskScheduler.cpp
        ${CMAKE_SOURCE_DIR}/Source/Parser/Private/Parser.cpp
        ${CMAKE_SOURCE_DIR}/Source/Network/Private/HttpClient.cpp
        ${CMAKE_SOURCE_DIR}/Source/Storage/Private/StorageProvider.cpp
)

# 链接测试框架
if (TEST_FRAMEWORK STREQUAL "Catch2")
    target_link_libraries(LetNewsToolTests PRIVATE Catch2::Catch2WithMain)
elseif (TEST_FRAMEWORK STREQUAL "GTest")
    target_link_libraries(LetNewsToolTests PRIVATE GTest::gtest GTest::gtest_main)
endif ()

# 链接其他依赖
if (CURL_FOUND)
    target_link_libraries(LetNewsToolTests PRIVATE ${CURL_LIBRARIES})
endif ()

if (WIN32)
    target_link_libraries(LetNewsToolTests PRIVATE ws2_32 winmm wldap32 crypt32 normaliz)
endif ()

# 注册测试
if (TEST_FRAMEWORK STREQUAL "Catch2")
    include(CTest)
    include(Catch)
    catch_discover_tests(LetNewsToolTests)
elseif (TEST_FRAMEWORK STREQUAL "GTest")
    include(GoogleTest)
    gtest_discover_tests(LetNewsToolTests)
else ()
    add_test(NAME AllTests COMMAND LetNewsToolTests)
endif ()

# 输出目录
set_target_properties(LetNewsToolTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/Build/Tests
)

