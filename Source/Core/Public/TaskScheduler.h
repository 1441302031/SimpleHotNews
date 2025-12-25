// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>

namespace LetNewsTool
{
    /**
 * FScheduledTask - 定时任务
 */
    struct LNT_API FScheduledTask
    {
        /** 任务ID */
        uint64 TaskId = 0;

        /** 任务名称 */
        FString Name;

        /** 执行时间点 */
        FDateTime NextRunTime;

        /** 执行间隔（毫秒） */
        int64 IntervalMs = 0;

        /** 是否重复执行 */
        bool bRepeat = false;

        /** 是否已取消 */
        bool bCancelled = false;

        /** 任务回调 */
        TFunction<void()> Callback;

        /** 比较运算符（用于优先队列） */
        bool operator>(const FScheduledTask &Other) const
        {
            return NextRunTime > Other.NextRunTime;
        }
    };

    /**
 * FTaskScheduler - 任务调度器
 * 支持定时任务和周期任务
 */
    class LNT_API FTaskScheduler
    {
    public:
        /** 单例获取 */
        static FTaskScheduler &Get();

        /** 初始化 */
        bool Initialize();

        /** 关闭 */
        void Shutdown();

        /** 是否正在运行 */
        bool IsRunning() const { return bIsRunning; }

        // ========================================================================
        // 任务管理
        // ========================================================================

        /**
     * 延迟执行任务
     * @param DelayMs 延迟时间（毫秒）
     * @param Callback 任务回调
     * @param Name 任务名称
     * @return 任务ID
     */
        uint64 ScheduleDelay(int64 DelayMs, TFunction<void()> Callback, const FString &Name = "");

        /**
     * 定时执行任务
     * @param RunTime 执行时间点
     * @param Callback 任务回调
     * @param Name 任务名称
     * @return 任务ID
     */
        uint64 ScheduleAt(FDateTime RunTime, TFunction<void()> Callback, const FString &Name = "");

        /**
     * 周期执行任务
     * @param IntervalMs 执行间隔（毫秒）
     * @param Callback 任务回调
     * @param Name 任务名称
     * @param bImmediateStart 是否立即开始第一次执行
     * @return 任务ID
     */
        uint64 ScheduleRepeat(int64 IntervalMs, TFunction<void()> Callback,
                              const FString &Name = "", bool bImmediateStart = false);

        /**
     * 取消任务
     * @param TaskId 任务ID
     * @return 是否成功
     */
        bool CancelTask(uint64 TaskId);

        /**
     * 取消所有任务
     */
        void CancelAll();

        /**
     * 获取待执行任务数
     */
        int32 GetPendingCount() const;

    private:
        FTaskScheduler() = default;

        ~FTaskScheduler() = default;

        FTaskScheduler(const FTaskScheduler &) = delete;

        FTaskScheduler &operator=(const FTaskScheduler &) = delete;

        /** 调度线程函数 */
        void SchedulerThread();

        /** 生成任务ID */
        uint64 GenerateTaskId();

    private:
        /** 任务优先队列 */
        std::priority_queue<FScheduledTask, std::vector<FScheduledTask>, std::greater<FScheduledTask> > TaskQueue;

        /** 互斥锁 */
        mutable std::mutex Mutex;

        /** 条件变量 */
        std::condition_variable CondVar;

        /** 调度线程 */
        std::thread SchedulerWorker;

        /** 是否正在运行 */
        std::atomic<bool> bIsRunning{false};

        /** 下一个任务ID */
        std::atomic<uint64> NextTaskId{1};
    };

    /**
 * FThreadPool - 线程池
 * 用于并发执行抓取任务
 */
    class LNT_API FThreadPool
    {
    public:
        /**
     * 构造函数
     * @param NumThreads 线程数量（默认为CPU核心数）
     */
        explicit FThreadPool(int32 NumThreads = 0);

        /** 析构函数 */
        ~FThreadPool();

        /**
     * 提交任务
     * @param Task 任务函数
     */
        void Submit(TFunction<void()> Task);

        /**
     * 等待所有任务完成
     */
        void WaitAll();

        /**
     * 获取线程数量
     */
        int32 GetThreadCount() const { return static_cast<int32>(Workers.size()); }

        /**
     * 获取待处理任务数
     */
        int32 GetPendingCount() const;

    private:
        /** 工作线程函数 */
        void WorkerThread();

    private:
        /** 工作线程 */
        std::vector<std::thread> Workers;

        /** 任务队列 */
        std::queue<TFunction<void()> > Tasks;

        /** 互斥锁 */
        mutable std::mutex Mutex;

        /** 条件变量 */
        std::condition_variable CondVar;

        /** 是否停止 */
        std::atomic<bool> bStop{false};

        /** 活跃任务数 */
        std::atomic<int32> ActiveTasks{0};
    };
} // namespace LetNewsTool