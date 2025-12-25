# ============================================================================
# 热点新闻爬虫 - CMake 构建配置
# Copyright (c) 2024 LetNewsTool. All Rights Reserved.
# ============================================================================

cmake_minimum_required(VERSION 3.20)
project(LetNewsTool VERSION 1.0.0 LANGUAGES CXX)

# ============================================================================
# C++ 标准配置
# ============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# 编译选项
# ============================================================================
if (MSVC)
    add_compile_options(/W4 /WX- /utf-8 /MP)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
    add_compile_definitions(NOMINMAX)
    add_compile_definitions(WIN32_LEAN_AND_MEAN)
else ()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif ()

# ============================================================================
# 输出目录配置
# ============================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/Build/Binaries/${CMAKE_SYSTEM_NAME})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/Build/Binaries/${CMAKE_SYSTEM_NAME})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/Build/Intermediate/${CMAKE_SYSTEM_NAME})

# 多配置生成器（如 Visual Studio）
foreach (CONFIG_TYPE ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${CONFIG_TYPE} CONFIG_TYPE_UPPER)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} ${CMAKE_SOURCE_DIR}/Build/Binaries/${CMAKE_SYSTEM_NAME}/${CONFIG_TYPE})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} ${CMAKE_SOURCE_DIR}/Build/Binaries/${CMAKE_SYSTEM_NAME}/${CONFIG_TYPE})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} ${CMAKE_SOURCE_DIR}/Build/Intermediate/${CMAKE_SYSTEM_NAME}/${CONFIG_TYPE})
endforeach ()

# ============================================================================
# 第三方依赖
# ============================================================================

# libcurl
find_package(CURL REQUIRED)
message(STATUS "Found libcurl: ${CURL_LIBRARIES}")

# RapidJSON (Header-only)
find_package(RapidJSON QUIET)
if (NOT RapidJSON_FOUND)
    set(RAPIDJSON_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/rapidjson/include)
endif ()

# spdlog (Header-only)
find_package(spdlog QUIET)
if (NOT spdlog_FOUND)
    set(SPDLOG_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/spdlog/include)
endif ()

# ============================================================================
# 包含目录
# ============================================================================
include_directories(
        ${CMAKE_SOURCE_DIR}/Source
        ${CURL_INCLUDE_DIRS}
        ${RAPIDJSON_INCLUDE_DIR}
        ${SPDLOG_INCLUDE_DIR}
)

# ============================================================================
# 源文件收集
# ============================================================================

# Core 模块
file(GLOB_RECURSE CORE_SOURCES
        "Source/Core/Private/*.cpp"
        "Source/Core/Public/*.h"
)

# Network 模块
file(GLOB_RECURSE NETWORK_SOURCES
        "Source/Network/Private/*.cpp"
        "Source/Network/Public/*.h"
)

# Parser 模块
file(GLOB_RECURSE PARSER_SOURCES
        "Source/Parser/Private/*.cpp"
        "Source/Parser/Public/*.h"
)

# Storage 模块
file(GLOB_RECURSE STORAGE_SOURCES
        "Source/Storage/Private/*.cpp"
        "Source/Storage/Public/*.h"
)

# Platform 模块
file(GLOB_RECURSE PLATFORM_SOURCES
        "Source/Platform/Private/*.cpp"
        "Source/Platform/Public/*.h"
)

# Crawler 模块
file(GLOB_RECURSE CRAWLER_SOURCES
        "Source/Crawler/Private/*.cpp"
        "Source/Crawler/Public/*.h"
)

# Application 模块
file(GLOB_RECURSE APPLICATION_SOURCES
        "Source/Application/Private/*.cpp"
        "Source/Application/Public/*.h"
)

# 所有源文件
set(ALL_SOURCES
        ${CORE_SOURCES}
        ${NETWORK_SOURCES}
        ${PARSER_SOURCES}
        ${STORAGE_SOURCES}
        ${PLATFORM_SOURCES}
        ${CRAWLER_SOURCES}
        ${APPLICATION_SOURCES}
        Launcher.cpp
)

# ============================================================================
# 可执行文件
# ============================================================================
add_executable(${PROJECT_NAME} ${ALL_SOURCES})

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE CURL::libcurl)

# Windows 特定链接
if (WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
            ws2_32
            winmm
            wldap32
            crypt32
            normaliz
    )
endif ()

# ============================================================================
# 安装配置
# ============================================================================
install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib
)

install(DIRECTORY Config/
        DESTINATION config
        FILES_MATCHING PATTERN "*.json"
)

# ============================================================================
# 测试配置（可选）
# ============================================================================
option(BUILD_TESTS "Build unit tests" OFF)

if (BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif ()

# ============================================================================
# 打印配置信息
# ============================================================================
message(STATUS "")
message(STATUS "========================================")
message(STATUS "  ${PROJECT_NAME} Build Configuration")
message(STATUS "========================================")
message(STATUS "  Version:          ${PROJECT_VERSION}")
message(STATUS "  C++ Standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  Compiler:         ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Output Directory: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "========================================")
message(STATUS "")
